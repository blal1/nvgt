# add_item
Adds an audio-based menu item.

`int dynamic_menu::add_item(string filename, string name = "");`

## Arguments:
* string filename: path to the audio file to play for this item.
* string name = "": optional identifier for this item.

## Returns:
int: the 1-based position of the new item, or -1 if the menu is running.

## Remarks:
Cannot be called while the menu is running. The audio file is played when the user navigates to this item.

## Example:

```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Audio Menu");
	
	dynamic_menu m;
	m.add_item("sounds/option1.ogg", "play");
	m.add_item("sounds/option2.ogg", "options");
	m.add_item("sounds/exit.ogg", "exit");
	
	int result = m.run("sounds/intro.ogg", false);
}
```
