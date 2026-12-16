# tts
The global tts_voice object used by the speech helpers module.

`tts_voice tts;`

## Remarks:
This is the main text-to-speech voice object used by all functions in the speech helpers module. You can configure it directly or use the `tts_config` function to open a configuration dialog.

## Example:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("TTS Object Demo");
	tts.set_rate(5);
	tts.set_volume(80);
	speak("Speaking with modified rate and volume.");
	wait(2000);
}
```
