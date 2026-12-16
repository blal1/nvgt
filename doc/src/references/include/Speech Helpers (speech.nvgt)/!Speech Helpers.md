# Speech Helpers
This include provides high-level text-to-speech output and configuration routines, making it easy to speak text using either the user's screen reader or SAPI voices.

The module maintains a global `tts_voice` object and configuration state, allowing you to speak text with a simple function call. It also provides utilities for saving and loading TTS configurations, and a built-in configuration dialog for users to customize their speech settings.

`#include "speech.nvgt"`

## Example

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Speech Demo");
	speak("Hello, welcome to the speech demo!");
	wait(2000);
	speak("Press escape to open TTS configuration, or enter to exit.");
	while (true) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) {
			tts_config(tts);
		}
		if (key_pressed(KEY_RETURN)) {
			speak("Goodbye!");
			wait(1500);
			exit();
		}
	}
}
```

## Remarks
The speech helpers module uses the built-in `screen_reader_speak` and `screen_reader_braille` functions when a screen reader is available, or falls back to SAPI TTS when no screen reader is detected. The `use_sr` global variable controls this behavior.

By default, the module will also output text to braille displays when speaking. You can disable this by passing `false` to the `braille` parameter of the `speak` function.

For large text (over 10,000 characters), the `speak` function automatically splits the text into smaller chunks to avoid overwhelming the speech engine.
