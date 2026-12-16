# raw_speak
Low-level speech function that outputs text using either screen reader or SAPI based on current settings.

`void raw_speak(string text, bool interrupt);`

## Arguments:
* string text: the text to speak.
* bool interrupt: whether to interrupt any currently speaking text.

## Remarks:
This is an internal function used by `speak`. It checks if a configuration form is active and reads settings from it, or uses the global settings otherwise.

If `use_sr` is true and a screen reader with speech capabilities is available, the text will be spoken using `screen_reader_speak`. Otherwise, it will use the global `tts` voice object.

Most users should use the `speak` function instead of calling this directly.

## Example:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Raw Speak Demo");
	raw_speak("This is a raw speak call.", true);
	wait(2000);
}
```
