# speak
Speak text with the screen reader, or with a text to speech voice if no screen reader is available or the player has turned its use off.

`bool speak(string text, bool interrupt = tts_default_interrupt, text_processing_callback@ processing_callback = tts_default_text_processing_callback, bool braille = true);`

## Arguments:
* string text: the text to speak.
* bool interrupt = tts_default_interrupt: whether to interrupt speech that is still in progress. If false, the text is spoken after it.
* text_processing_callback@ processing_callback = tts_default_text_processing_callback: a function that receives the text and returns the text to speak instead, or null.
* bool braille = true: whether to also show the text on the braille display of the screen reader.

## Returns:
bool: always true, even if nothing could be spoken.

## Remarks:
The function returns at once and does not wait for the speech to finish.

The original text is stored in the global `speechbuff` property, before the callback changes it.

Text of more than 10000 characters is sent to the speech engine in pieces of up to 4096 characters, split at spaces where possible.

## Example:
```NVGT
#include "speech.nvgt"

void main() {
	show_window("Speech Example");
	int health = 80;
	speak("You are in a dark forest.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_H)) speak(health + " health");
		if (key_pressed(KEY_D)) {
			health -= 10;
			speak("Ouch!");
			speak(health + " health left", false); // Wait for the first message.
		}
	}
}
```
