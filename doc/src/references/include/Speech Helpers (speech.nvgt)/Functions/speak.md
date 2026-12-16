# speak
Speaks the given text using either the screen reader or SAPI TTS, depending on availability and user configuration.

`bool speak(string text, bool interrupt = tts_default_interrupt, text_processing_callback@ processing_callback = tts_default_text_processing_callback, bool braille = true);`

## Arguments:
* string text: the text to speak.
* bool interrupt = tts_default_interrupt: whether to interrupt any currently speaking text.
* text_processing_callback@ processing_callback = tts_default_text_processing_callback: an optional callback function to process the text before speaking.
* bool braille = true: whether to also output the text to braille displays.

## Returns:
bool: always returns true.

## Remarks:
This function stores the original text in the `speechbuff` global variable before any processing is applied. If a processing callback is provided, the text is passed through it before being spoken.

For very long text (over 10,000 characters), the function automatically splits the text into smaller chunks to avoid issues with speech engines.

## Example:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Speech Example");
	speak("Hello world!");
	wait(2000);
	speak("This text will interrupt.", true);
	wait(1500);
}
```
