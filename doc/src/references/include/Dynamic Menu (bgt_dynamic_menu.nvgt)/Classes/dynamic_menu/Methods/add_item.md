# add_item
Adds an item that is a sound file.

`int dynamic_menu::add_item(string filename, string name = "");`

## Arguments:
* string filename: the sound file to play when the user moves to this item.
* string name = "": a name that identifies the item. The user never hears it.

## Returns:
int: the position of the new item, starting from 1, or -1 if the menu is running.

## Remarks:
The file isn't checked until the user moves to the item. If it can't be loaded, the menu closes and `run` returns -1.

## Example
```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Audio menu");
	dynamic_menu m;
	m.add_item("sounds/play.ogg", "play");
	m.add_item("sounds/exit.ogg", "exit");
	int result = m.run("sounds/intro.ogg", false);
	if (result == -1) alert("Error", "A sound of the menu is missing.");
}
```
