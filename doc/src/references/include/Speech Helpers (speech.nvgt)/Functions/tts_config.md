# tts_config
Open a dialog in which the player can choose a voice, its rate and its volume.

`void tts_config(tts_voice@ v, bool main_config = false);`

## Arguments:
* tts_voice@ v: the voice object to configure.
* bool main_config = false: whether this is the voice that the `speak()` function uses. If true, the dialog has a check box for using the screen reader, and settings are applied while the player changes them. Only pass true together with the global `tts` object.

## Remarks:
The dialog contains:
* a check box to use the screen reader when it is available, if main_config is true,
* the list of voices,
* a slider for the rate, from -10 to 10,
* a slider for the volume, from 0 to 100,
* buttons to save or cancel.

The function returns when the player presses one of the buttons. If the player cancels, the previous settings are restored.

The settings are not written to disk. Call `tts_dump_config()` afterwards and store the result yourself, as shown in the example.

The volume slider currently does not fit the volume of a `tts_voice`, which goes from -100 to 0. As soon as the player moves the slider, the voice is set to full volume, whatever the slider says. If players of your game need to change the volume of the voice, offer your own setting for `tts.volume`.

## Example:
```NVGT
#include "speech.nvgt"

void main() {
	show_window("TTS Config Demo");
	if (file_exists("speech.txt")) tts_load_config(file_get_contents("speech.txt"), tts);
	speak("Press enter to change the speech settings, or escape to exit.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_RETURN)) {
			tts_config(tts, true);
			file_put_contents("speech.txt", tts_dump_config(tts, true));
		}
	}
}
```
