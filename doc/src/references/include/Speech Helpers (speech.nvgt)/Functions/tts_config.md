# tts_config
Opens an audio form dialog for configuring text-to-speech settings.

`void tts_config(tts_voice@ v, bool main_config = false);`

## Arguments:
* tts_voice@ v: a handle to the tts_voice object to configure.
* bool main_config = false: if true, includes a checkbox to toggle screen reader usage and updates settings in real-time.

## Remarks:
The configuration dialog includes:
* A checkbox to use the screen reader when available (only shown when `main_config` is true)
* A list of available voices
* A slider for speech rate (-10 to 10)
* A slider for volume (0 to 100, where 100 is the full volume of the voice, 0 in its `volume` property)
* Save and Cancel buttons

If the user cancels the dialog, any changes made during the configuration are reverted to their original values.

When `main_config` is true, the global `tts_config_form` handle is set during configuration, allowing the `raw_speak` function to read settings from the form in real-time.

## Example:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("TTS Config Demo");
	speak("Press enter to configure text-to-speech settings.");
	while (!key_pressed(KEY_RETURN)) wait(5);
	tts_config(tts, true);
	speak("Configuration complete.");
	wait(1500);
}
```
