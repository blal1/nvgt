# tts_load_config
Apply settings that were saved with `tts_dump_config()`.

`bool tts_load_config(string c, tts_voice@ v);`

## Arguments:
* string c: the settings.
* tts_voice@ v: the voice object to change.

## Returns:
bool: true if the settings were applied, false if the string has fewer than 4 parts.

## Remarks:
If the voice in the settings is "default" or is not installed on this computer, the current voice is kept and the other settings are still applied. The function returns true in this case too.

If the string has a fifth part, the global `use_sr` property is set from it.

## Example:
```NVGT
#include "speech.nvgt"

void main() {
	show_window("TTS Config Load");
	// Keep the current voice, with rate 3 and volume -10, and do not use the screen reader.
	if (tts_load_config("default||3||0||-10||0", tts)) speak("The settings were loaded.");
	else speak("The settings are damaged.");
	wait(3000);
}
```
