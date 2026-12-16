# tts_default_interrupt
The default value for the interrupt parameter in the speak function.

`bool tts_default_interrupt;`

## Remarks:
This variable defaults to true, meaning that calls to `speak` will interrupt any currently speaking text by default. You can change this to false if you want `speak` to queue text instead of interrupting.

## Example:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Default Interrupt Demo");
	tts_default_interrupt = false;
	speak("First message.");
	speak("Second message will queue.");
	speak("Third message will also queue.");
	wait(5000);
}
```
