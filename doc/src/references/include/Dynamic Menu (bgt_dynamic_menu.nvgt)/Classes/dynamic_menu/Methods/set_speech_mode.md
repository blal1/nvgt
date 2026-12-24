# set_speech_mode
Chooses whether text is spoken by a voice or by the screen reader.

`bool dynamic_menu::set_speech_mode(int speech_output);`

## Arguments:
* int speech_output: 0 for a `tts_voice` object, or a number from 1 to 4 for the screen reader.

## Returns:
bool: true on success, false if the number is out of range.

## Remarks:
In BGT, each number stood for a particular screen reader. In NVGT all four use whichever one is running.

If no screen reader is running, `run` returns -1 at the first text it should speak. For this reason, only choose this mode after checking for one, as in the example.

## Example
```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Speech mode");
	dynamic_menu m;
	if (screen_reader_detect() != "") m.set_speech_mode(1);
	m.add_item_tts("Play");
	m.add_item_tts("Exit");
	m.run("Main menu", true);
}
```
