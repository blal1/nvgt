#!/bin/bash
# Runs the test cases in several processes at once, which takes about 2 minutes instead of 10. AI-generated.
# usage: test/parallel.sh [name of a test case ...]   Without names, runs all of them.
# NVGT can name the program to use instead of release/nvgt. The output is written to build/testlog. Don't start this twice at the same time, as the tests share files and ports.
set -u
cd "$(dirname "$0")" || exit 2
nvgt="${NVGT:-../release/nvgt}"
logs=../build/testlog
parts=8
timing=" wait_accuracy.nvgt timer.nvgt hrtf.nvgt samples.nvgt " # These measure time, so nothing else must run beside them.
slow=" sound_environment.nvgt internet_registration.nvgt "
mkdir -p tmp "$logs"
rm -f "$logs"/*.log
run() { # usage: run <name of the log> <seconds> <test case> ...
	local name="$1" limit="$2" file options=()
	shift 2
	for file in "$@"; do options+=("-t${file%.nvgt}.nvgt"); done
	timeout "$limit" "$nvgt" tests.nvgt -- -n "${options[@]}" > "$logs/$name.log" 2>&1
	local code=$?
	[[ $code == 0 ]] && grep -aq "tests passed successfully" "$logs/$name.log" && return
	echo "part $name failed with exit code $code" >> "$logs/$name.log"
}
if [[ $# -gt 0 ]]; then run selected 600 "$@"; else
	cases=()
	for file in case/*.nvgt; do
		file="${file#case/}"
		[[ "$timing$slow" == *" $file "* ]] || cases+=("$file")
	done
	for ((part = 0; part < parts; part++)); do
		files=()
		for ((i = part; i < ${#cases[@]}; i += parts)); do files+=("${cases[i]}"); done
		run "$part" 300 "${files[@]}" &
	done
	for file in $slow; do run "${file%.nvgt}" 420 "$file" & done
	wait
	run timing 240 $timing
fi
grep -ahE "tests (have )?passed" "$logs"/*.log
if grep -ahE -A2 "FAILED|^part .* failed|rror:|ERROR" "$logs"/*.log; then exit 1; fi
