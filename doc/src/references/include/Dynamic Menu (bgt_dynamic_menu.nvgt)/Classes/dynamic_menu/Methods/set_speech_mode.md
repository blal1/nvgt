# set_speech_mode
Sets the speech output mode.

`bool dynamic_menu::set_speech_mode(int speech_output);`

## Arguments:
* int speech_output: speech mode (0-4).

## Returns:
bool: true if the mode was valid, false otherwise.

## Remarks:
Speech modes:
* 0: Use TTS object (SAPI)
* 1-4: Use screen_reader_speak with the given priority/mode

## Example:

```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Speech Mode");
	
	dynamic_menu m;
	m.set_speech_mode(1); // Use screen reader
	m.add_item_tts("Option 1");
	m.run("Menu", true);
}
```
