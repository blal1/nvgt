# tts_dump_config
Serializes the current TTS settings into a string that can be saved to a file.

`string tts_dump_config(tts_voice@ v, bool save_screen_reader_setting = false);`

## Arguments:
* tts_voice@ v: a handle to the tts_voice object to serialize.
* bool save_screen_reader_setting = false: whether to include the screen reader toggle setting in the output.

## Returns:
string: a serialized string containing the voice name, rate, and volume (and optionally the screen reader setting), separated by "||".

## Remarks:
The returned format is: `voice_name||rate||0||volume` or `voice_name||rate||0||volume||sr_enabled` if `save_screen_reader_setting` is true.

The third field (always "0") is reserved for future use.

## Example:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("TTS Config Dump");
	tts.set_rate(5);
	tts.set_volume(-20);
	string config = tts_dump_config(tts, true);
	speak("Configuration: " + config);
	wait(3000);
}
```
