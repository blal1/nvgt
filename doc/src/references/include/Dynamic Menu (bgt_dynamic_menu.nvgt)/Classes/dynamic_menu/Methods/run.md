# run
Displays and runs the menu.

`int dynamic_menu::run(string intro, bool is_intro_tts);`

## Arguments:
* string intro: introductory text or audio filename.
* bool is_intro_tts: true if intro is text to speak, false if it's an audio filename.

## Returns:
int: the 1-based index of the selected item, 0 if Escape was pressed, or -1 on error.

## Remarks:
This is a blocking method that runs until the user makes a selection or cancels (if `allow_escape` is true).

## Example:

```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Run Menu");
	
	dynamic_menu m;
	m.add_item_tts("Play");
	m.add_item_tts("Quit");
	
	int choice = m.run("Select an option", true);
	
	if (choice == 1) {
		// Play
	} else if (choice == 2 || choice == 0) {
		exit();
	}
}
```
