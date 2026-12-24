# tts_default_text_processing_callback
A function that changes all text before `speak()` speaks it, or null. The default is null.

`text_processing_callback@ tts_default_text_processing_callback;`

## Remarks:
The function must match `funcdef string text_processing_callback(const string&in text);`. It receives the text and returns what should be spoken instead. The result is also what is shown in braille. A common use is to correct the pronunciation of names.

## Example:
```NVGT
#include "speech.nvgt"

string fix_names(const string&in text) {
	return text.replace("Xyrr", "Zeer");
}

void main() {
	show_window("Text Processing Demo");
	@tts_default_text_processing_callback = fix_names;
	speak("Xyrr the wizard enters the room.");
	wait(3000);
}
```
