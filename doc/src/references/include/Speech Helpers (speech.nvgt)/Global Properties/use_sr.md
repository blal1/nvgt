# use_sr
Controls whether to use the screen reader for speech output when available.

`bool use_sr;`

## Remarks:
When set to true (the default), the speech functions will use the user's screen reader for speech output if one with speech capabilities is detected. When set to false, SAPI TTS will always be used.

This variable can be automatically set via the TTS configuration dialog or by loading a saved configuration with `tts_load_config`.

## Example:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Use SR Demo");
	use_sr = false; // Force SAPI TTS
	speak("This will always use SAPI TTS.");
	wait(2000);
	use_sr = true; // Allow screen reader
	speak("This may use your screen reader if available.");
	wait(2000);
}
```
