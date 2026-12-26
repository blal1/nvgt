#!/bin/bash
# AI generated test of what NVGT needs from a Linux system: Speech Dispatcher, zenity and symbolic links. Nothing is heard or seen, as the server, the screen and the session bus are private ones that end with the script.
# usage: test/linux/run.sh [path of nvgt, by default release/nvgt]
# On Debian and Ubuntu, it needs: sudo apt install dbus libspeechd2 speech-dispatcher xauth xdotool xvfb zenity
set -u
here="$(cd "$(dirname "$0")" && pwd)"
nvgt="$(realpath "${1:-$here/../../release/nvgt}")"
if [[ "$(uname -s)" != Linux ]]; then
	echo "This test is for Linux."
	exit 2
fi
for program in dbus-run-session speech-dispatcher xauth xdotool xvfb-run zenity "$nvgt"; do
	if ! command -v "$program" > /dev/null; then
		echo "$program is missing."
		exit 2
	fi
done
if [[ -z "${NVGT_TEST_SESSION:-}" ]]; then
	export NVGT_TEST_SESSION=1
	unset WAYLAND_DISPLAY SDL_VIDEODRIVER SDL_VIDEO_DRIVER
	export GDK_BACKEND=x11 SDL_AUDIODRIVER=dummy LC_ALL=C.UTF-8 NO_AT_BRIDGE=1
	exec dbus-run-session -- xvfb-run -a bash "$here/run.sh" "$nvgt"
fi

work="$(mktemp -d)"
server=""
failures=0
finish() {
	stop_server
	rm -r "$work"
}
passed() { echo "passed: $1"; }
failed() {
	echo "FAILED: $1"
	failures=$((failures + 1))
}

mkdir -p "$work/config/modules" "$work/log" "$work/runtime" "$work/broken"
chmod 700 "$work/runtime"
export XDG_RUNTIME_DIR="$work/runtime"
export SPEECHD_ADDRESS="unix_socket:$work/speechd.sock"
export SPEECHD_CMD=/bin/false # So that the library can't start a server that would be heard.
cat > "$work/config/speechd.conf" << END
LogLevel 4
DefaultLanguage "en"
AudioOutputMethod "alsa"
AudioALSADevice "null"
AddModule "nvgttest" "sd_generic" "nvgttest.conf"
DefaultModule nvgttest
END
cat > "$work/config/modules/nvgttest.conf" << END
GenericExecuteSynth "echo \\'\$DATA\\' >> $work/spoken.txt"
GenericLanguage "en" "en" "utf-8"
GenericDefaultCharset "utf-8"
AddVoice "en" "MALE1" "one"
AddVoice "en" "FEMALE1" "two"
END
start_server() {
	speech-dispatcher --run-single --timeout 0 --config-dir "$work/config" --log-dir "$work/log" --pid-file "$work/speechd.pid" --communication-method unix_socket --socket-path "$work/speechd.sock" > "$work/log/output.txt" 2>&1 &
	server=$!
	for _ in {1..100}; do
		[[ -S "$work/speechd.sock" ]] && return 0
		sleep 0.1
	done
	echo "Speech Dispatcher doesn't start:"
	cat "$work/log/output.txt"
	return 1
}
stop_server() {
	if [[ -n "$server" ]]; then
		kill "$server" 2> /dev/null
		wait "$server" 2> /dev/null
	fi
	server=""
	rm -f "$work/speechd.sock"
}
trap finish EXIT

echo "== Speech Dispatcher"
if timeout 60 "$nvgt" "$here/speech.nvgt" -- unreachable "$work"; then passed "no server"; else failed "no server"; fi
# A file that isn't a library hides the real one.
echo "not a library" > "$work/broken/libspeechd.so.2"
cp "$work/broken/libspeechd.so.2" "$work/broken/libspeechd.so"
if LD_LIBRARY_PATH="$work/broken" timeout 60 "$nvgt" "$here/speech.nvgt" -- no_library "$work"; then passed "no library"; else failed "no library"; fi
if start_server; then
	timeout 180 "$nvgt" "$here/speech.nvgt" -- server "$work" &
	program=$!
	while kill -0 "$program" 2> /dev/null; do
		if [[ -e "$work/restart" && ! -e "$work/restart_done" ]]; then
			stop_server
			start_server
			touch "$work/restart_done"
		fi
		if [[ -e "$work/stop" && ! -e "$work/stop_done" ]]; then
			stop_server
			touch "$work/stop_done"
		fi
		sleep 0.05
	done
	if wait "$program"; then passed "with a server"; else
		failed "with a server"
		tail -n 40 "$work"/log/*
	fi
else failed "with a server"; fi

echo "== Dialogs of $(zenity --version)"
# Shows a dialog, presses a key in it and compares what the function returned.
dialog() {
	local kind="$1" key="$2" expected="$3" result window program
	timeout 60 "$nvgt" "$here/dialogs.nvgt" -- "$kind" > "$work/result.txt" &
	program=$!
	if window="$(timeout 30 xdotool search --sync --onlyvisible --name '^NVGT test$' | head -n 1)" && [[ -n "$window" ]]; then
		sleep 1
		timeout 10 xdotool windowfocus --sync "$window" # There is no window manager that would do it.
		xdotool key "$key"
	else echo "The dialog $kind didn't appear."; fi
	wait "$program"
	result="$(cat "$work/result.txt")"
	if [[ "$result" == "$expected" ]]; then passed "$kind, $key"; else failed "$kind, $key: $result instead of $expected"; fi
}
dialog input Return "default|0"
dialog input Escape "|-12"
dialog info Escape "true|0"
dialog question Return "1|0"
dialog question alt+n "2|0"
dialog alert Return "1|0"
dialog alert Escape "1|0"
without_display() {
	local result
	result="$(env -u DISPLAY timeout 60 "$nvgt" "$here/dialogs.nvgt" -- "$1" 2> /dev/null)"
	if [[ "$result" == $2 ]]; then passed "$1 without a display"; else failed "$1 without a display: $result instead of $2"; fi
}
without_display input "|4"
without_display info "false|4"
without_display alert "-1|[1-9]*"

echo "== Test cases"
if (cd "$here/.." && env -u DISPLAY timeout 600 "$nvgt" tests.nvgt -- -n -v -tlinux_dialogs.nvgt -tprogram_link.nvgt -tspeech_dispatcher.nvgt -ttts_voice_create.nvgt); then passed "test cases"; else failed "test cases"; fi

echo "$failures failures"
[[ "$failures" == 0 ]]
