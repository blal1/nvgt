# stop_speech
Stops any currently speaking text from both the screen reader and SAPI TTS.

`void stop_speech();`

## Example:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Stop Speech Demo");
	speak("This is a long sentence that will be interrupted when you press space.", false);
	while (!key_pressed(KEY_SPACE)) wait(5);
	stop_speech();
	speak("Speech stopped!");
	wait(1500);
}
```
