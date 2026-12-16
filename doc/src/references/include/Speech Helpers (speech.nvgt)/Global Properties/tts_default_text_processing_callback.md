# tts_default_text_processing_callback
The default text processing callback function used by speak.

`text_processing_callback@ tts_default_text_processing_callback;`

## Remarks:
This funcdef handle allows you to set a default callback that processes all text before it is spoken. The callback receives the text as input and should return the processed text.

By default, this is set to null (no processing). You can assign a function that modifies the text, such as adding pronunciation hints or filtering content.

The funcdef signature is: `funcdef string text_processing_callback(const string&in text);`

## Example:

```NVGT
#include "speech.nvgt"

string add_pauses(const string&in text) {
	return text.replace(",", ", ,");
}

void main() {
	show_window("Text Processing Demo");
	@tts_default_text_processing_callback = add_pauses;
	speak("Hello, world, this has pauses.");
	wait(3000);
}
```
