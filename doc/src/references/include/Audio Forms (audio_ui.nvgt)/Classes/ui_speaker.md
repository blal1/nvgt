# ui_speaker
The interface through which forms speak. Implement it to let a voice of your own read the forms, or to find out in a test what is spoken.

1. `void speak(const string&in text, bool interrupt);`
2. `void stop();`

## Arguments (1):
* const string&in text: what should be spoken, already translated.
* bool interrupt: whether present speech should be cut off. If it is false, the text must wait until everything before it has been spoken.

## Remarks:
Assign your object to the `speaker` property of a form, or to the global property `ui_default_speaker` to use it for all forms that have none.

The class `ui_speech_speaker` is the usual implementation. It calls the function `speak` of speech.nvgt, so that the user's screen reader is used if there is one, and `tts_default_text_processing_callback` is applied.

## Example:
```NVGT
#include "audio_ui.nvgt"

class narrator : ui_speaker {
	tts_voice voice;
	void speak(const string&in text, bool interrupt) { voice.speak(text, interrupt); }
	void stop() { voice.stop(); }
}

void main() {
	show_window("Narrator");
	narrator n;
	n.voice.rate = 3;
	ui_form f("A form with its own voice");
	@f.speaker = n;
	f.add_button("OK", ui_button_default);
	f.run();
}
```
