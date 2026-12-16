# speechbuff
Stores the most recently spoken text before any processing callbacks were applied.

`string speechbuff;`

## Remarks:
This variable is updated each time `speak` is called, containing the original text before any text processing callback is applied. This can be useful for logging or reviewing what was spoken.

## Example:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Speech Buffer Demo");
	speak("Hello world!");
	println("Last spoken: " + speechbuff);
	wait(2000);
}
```
