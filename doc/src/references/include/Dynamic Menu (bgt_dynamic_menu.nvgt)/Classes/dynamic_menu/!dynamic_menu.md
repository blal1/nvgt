# dynamic_menu
A dynamic, accessible menu system with audio and TTS support.

`dynamic_menu();`

## Remarks:
When constructed, the menu is initialized with these defaults:
* `wrap`: true
* `allow_escape`: true
* `enable_home_and_end`: false
* `speech_output`: 0 (use TTS object)

Call `add_item()` or `add_item_tts()` to add menu options, then call `run()` to display and interact with the menu.

## Example:

```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Simple Menu");
	
	dynamic_menu m;
	m.add_item_tts("Option 1");
	m.add_item_tts("Option 2");
	m.add_item_tts("Option 3");
	
	int choice = m.run("Select an option", true);
	
	if (choice > 0) {
		alert("Selected", "You chose option " + choice);
	}
}
```
