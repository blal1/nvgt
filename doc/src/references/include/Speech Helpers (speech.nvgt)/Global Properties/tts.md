# tts
The voice that is used when text is not spoken by the screen reader.

`tts_voice tts;`

## Remarks:
Change its properties to adjust the speech, or let the player do so with `tts_config()`. The volume goes from -100 (silent) to 0 (full volume), and the rate from -10 to 10. The settings do not affect the screen reader.

## Example:
```NVGT
#include "speech.nvgt"

void main() {
	show_window("TTS Object Demo");
	use_sr = false; // Otherwise the screen reader speaks if there is one.
	tts.rate = 5;
	tts.volume = -20;
	speak("This is spoken faster and more quietly than usual.");
	wait(3000);
}
```
