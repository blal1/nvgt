# tts_load_config
Loads TTS settings from a previously serialized configuration string.

`bool tts_load_config(string c, tts_voice@ v);`

## Arguments:
* string c: the serialized configuration string (as produced by `tts_dump_config`).
* tts_voice@ v: a handle to the tts_voice object to configure.

## Returns:
bool: true if the configuration was loaded successfully, false if the string format was invalid.

## Remarks:
This function expects the configuration string in the format produced by `tts_dump_config`: `voice_name||rate||reserved||volume` or `voice_name||rate||reserved||volume||sr_enabled`.

If the voice name is not "default", the function will attempt to find and set the voice by name. If the voice is not found, it will be skipped.

If a fifth element is present, it will be used to set the global `use_sr` variable.

## Example:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("TTS Config Load");
	string saved_config = "default||3||0||-10||1";
	if (tts_load_config(saved_config, tts)) {
		speak("Configuration loaded successfully!");
	} else {
		speak("Failed to load configuration.");
	}
	wait(2000);
}
```
