#!/bin/bash
# Checks the documentation against the source and a finished build of NVGT. AI-generated, like the rest of this folder, see readme.md.
# usage: doc/check/check.sh links|examples|signatures|includes|mentions [part of a path ...]
# NVGT can name the program to use instead of release/nvgt, and PYTHON the interpreter. The results are written to build/doccheck.
set -u
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
if command -v cygpath > /dev/null; then # Python and NVGT need paths of Windows.
	here="$(cygpath -m "$here")"
	root="$(cygpath -m "$root")"
fi
nvgt="${NVGT:-$root/release/nvgt}"
python="${PYTHON:-python}"
out="$root/build/doccheck"
export PYTHONDONTWRITEBYTECODE=1
check="${1:-}"
[[ $# -gt 0 ]] && shift
mkdir -p "$out"

# Compiles all examples without running them, in 6 processes.
examples() {
	local script=examples.nvgt part failed=0
	case "$*" in
		*plugin/unicode*) script=examples_unicode.nvgt ;; # These plugins replace names of others.
		*plugin/legacy_sound*|*plugin/notifications*) script=examples_legacy.nvgt ;;
	esac
	mkdir -p "$out/all"
	"$python" "$here/extract.py" "$root" "$out/all" "$@" || return 1
	if [[ ! -s "$out/all/list.txt" ]]; then
		echo "No example was found, so nothing was checked."
		return 1
	fi
	for part in 0 1 2 3 4 5; do
		mkdir -p "$out/$part"
		rm -f "$out/$part/report.txt"
		awk -v part=$part 'NR % 6 == part {gsub(/ex_[0-9]+_[0-9]+\|/, "../all/&"); print}' "$out/all/list.txt" > "$out/$part/list.txt"
		"$nvgt" "$here/$script" -- "$out/$part" &
	done
	wait
	for part in 0 1 2 3 4 5; do
		if [[ ! -f "$out/$part/report.txt" ]]; then
			echo "Part $part ended early."
			failed=1
		elif [[ -s "$out/$part/report.txt" ]]; then
			cat "$out/$part/report.txt"
			failed=1
		fi
	done
	return $failed
}
# Lists everything that the engine registers.
predefined() { "$nvgt" "--generate-predefined=$out/as.predefined" > "$out/predefined.log" 2>&1 || { cat "$out/predefined.log"; exit 1; }; }

case "$check" in
	links) "$python" "$here/links.py" "$root" ;;
	examples) examples "$@" ;;
	signatures) predefined; "$python" "$here/signatures.py" "$root" "$out/as.predefined" "$@" ;;
	includes) "$python" "$here/includes.py" "$root" "$@" ;;
	mentions) predefined; "$python" "$here/mentions.py" "$root" "$out/as.predefined" "$@" ;;
	*) sed -n 3,4p "$0"; exit 2 ;;
esac
