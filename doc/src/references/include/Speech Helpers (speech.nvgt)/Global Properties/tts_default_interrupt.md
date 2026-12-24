# tts_default_interrupt
Whether `speak()` interrupts speech that is still in progress when its interrupt argument is left out. The default is true.

`bool tts_default_interrupt;`

## Example:
```NVGT
#include "speech.nvgt"

void main() {
	show_window("Default Interrupt Demo");
	tts_default_interrupt = false;
	speak("First message.");
	speak("The second message waits for the first.");
	speak("This one interrupts both of them.", true);
	wait(5000);
}
```
