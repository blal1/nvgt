# Dynamic Menu
This include provides the `dynamic_menu` class of BGT, so that older games can be ported with few changes. The items of a menu can be sound files, spoken text, or a mixture of both.

`#include "bgt_dynamic_menu.nvgt"`

## Example
```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Menu example");
	dynamic_menu m;
	m.add_item_tts("Start game", "start");
	m.add_item_tts("Options", "options");
	m.add_item_tts("Exit", "exit");
	int result = m.run("Main menu. Use the up and down arrow keys, then press enter.", true);
	if (result == 0) return; // Escape was pressed.
	alert("Result", "You chose item " + result + ", named " + m.get_item_name(result));
}
```

## Remarks:
Items are numbered from 1. `run` returns 0 if the user pressed escape, and -1 if there was an error.

For new projects, consider the `menu` class of menu.nvgt instead. It speaks through the screen reader without any configuration, and adds sounds, first letter navigation, searching and a mode that doesn't block your program.

These are the differences with BGT:
* The file is called bgt_dynamic_menu.nvgt instead of dynamic_menu.bgt.
* Positions and results are of type int instead of double.
* `add_multiple_items` is new.
* All the screen reader modes of `set_speech_mode` do the same thing.
