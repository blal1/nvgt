# set_tts_object
Sets the voice that speaks the menu when the speech mode is 0.

`bool dynamic_menu::set_tts_object(tts_voice@ handle);`

## Arguments:
* tts_voice@ handle: the voice to use, or null to let the menu create one with default settings.

## Returns:
bool: true on success, false if the menu is running.

## Example
```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Menu voice");
	tts_voice voice;
	voice.rate = 3; // Between -10 and 10.
	dynamic_menu m;
	m.set_tts_object(voice);
	m.add_item_tts("Play");
	m.add_item_tts("Exit");
	m.run("This menu speaks a little faster", true);
}
```
