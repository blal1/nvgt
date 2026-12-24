# use_sr
Whether `speak()` uses the screen reader when one is available. The default is true.

`bool use_sr;`

## Remarks:
If this is false, `speak()` always uses the `tts` object. Text is still sent to the braille display. The player can change this in the dialog of `tts_config()`, and `tts_load_config()` sets it if the setting was saved.

## Example:
```NVGT
#include "speech.nvgt"

void main() {
	show_window("Use SR Demo");
	speak("Press S to turn the use of your screen reader on or off.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_S)) {
			stop_speech();
			use_sr = !use_sr;
			speak(use_sr ? "Using the screen reader if there is one." : "Using text to speech.");
		}
	}
}
```
