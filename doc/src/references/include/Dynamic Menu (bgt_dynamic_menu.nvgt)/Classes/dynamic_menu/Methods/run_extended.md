# run_extended
Displays and runs the menu with additional options.

`int dynamic_menu::run_extended(string intro, bool is_intro_tts, int start_position, bool auto_speak_first);`

## Arguments:
* string intro: introductory text or audio filename.
* bool is_intro_tts: true if intro is text, false if audio.
* int start_position: 1-based item to start on (0 for none).
* bool auto_speak_first: if true and start_position > 0, speak that item when intro finishes.

## Returns:
int: the 1-based index of the selected item, 0 if Escape was pressed, or -1 on error.

## Remarks:
Use this method when you want to resume a menu at a specific position or customize the initial state.

## Example:

```NVGT
#include "bgt_dynamic_menu.nvgt"

int last_position = 1;

void main() {
	show_window("Extended Menu");
	
	dynamic_menu m;
	m.add_item_tts("Option A");
	m.add_item_tts("Option B");
	m.add_item_tts("Option C");
	
	// Start at the last selected position
	int choice = m.run_extended("Menu", true, last_position, true);
	
	if (choice > 0) {
		last_position = choice;
	}
}
```
