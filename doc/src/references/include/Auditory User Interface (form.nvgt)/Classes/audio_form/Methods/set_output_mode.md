# set_output_mode
A BGT method that chose between a screen reader and SAPI. It has no useful effect in NVGT.

`bool audio_form::set_output_mode(int speech_output, bool progress_bars_beep = false);`

## Arguments:
* int speech_output: a number from 0 to 4, which is ignored.
* bool progress_bars_beep = false: leave this set to false.

## Returns:
bool: true if `speech_output` is between 0 and 4, false otherwise.

## Remarks:
Remove calls to this method when you port a BGT game. Forms speak with the `speak` function of speech.nvgt, which uses a screen reader if there is one and the global `tts` voice otherwise. To always use the voice, set the global variable `use_sr` to false.

Passing true for `progress_bars_beep` was meant to make progress bars beep instead of speaking. In this version of the include an exception is thrown the next time that a progress bar must announce its value.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Speech settings");
	use_sr = false; // What form.set_output_mode(0) did in BGT.
	tts.rate = 2;
	audio_form f;
	f.create_window("Spoken by the tts voice", false);
	int close = f.create_button("Close", true, true);
	f.focus(close);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
	}
}
```
