# stop_speech
Silence both the screen reader and the `tts` object.

`void stop_speech();`

## Example:
```NVGT
#include "speech.nvgt"

void main() {
	show_window("Stop Speech Demo");
	speak("This is a long sentence that keeps going until it is finished or until you press the control key, whichever comes first.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LCTRL) or key_pressed(KEY_RCTRL)) stop_speech();
	}
}
```
