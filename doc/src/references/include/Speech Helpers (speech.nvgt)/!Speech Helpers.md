# Speech Helpers
This include gives you one function, `speak()`, that reads text with the player's screen reader if one is running and with a text to speech voice if not. It also has a dialog that lets the player choose a voice.

`#include "speech.nvgt"`

## Example
```NVGT
#include "speech.nvgt"

void main() {
	show_window("Speech Demo");
	speak("Press space to hear a message, F1 to choose a voice, or escape to exit.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) speak("Hello!");
		if (key_pressed(KEY_F1)) tts_config(tts, true);
	}
}
```

## Remarks
If the global `use_sr` property is true, which is the default, and a screen reader that can speak is running, `speak()` uses `screen_reader_speak()`. In all other cases it uses the global `tts` object, which is a `tts_voice`.

The text is also sent to the braille display of the screen reader. This happens even if `use_sr` is false, unless you pass false for the braille argument of `speak()`.

Several other includes, such as form.nvgt, use this one for their speech, so the settings made here apply to them too.
