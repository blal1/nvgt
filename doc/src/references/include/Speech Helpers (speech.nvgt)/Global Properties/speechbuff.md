# speechbuff
The text that was last passed to `speak()`, before any text processing callback changed it.

`string speechbuff;`

## Remarks:
A common use is a key that repeats the last message.

## Example:
```NVGT
#include "speech.nvgt"

void main() {
	show_window("Speech Buffer Demo");
	speak("You found 3 gold coins. Press R to hear this again.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_R)) speak(speechbuff);
	}
}
```
