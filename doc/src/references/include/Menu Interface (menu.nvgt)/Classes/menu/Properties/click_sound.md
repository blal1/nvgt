# click_sound
The sound played when the user moves to another item.

`string menu::click_sound;`

## Remarks:
Like all the sounds of the menu, this is a filename, to which `sounds_prefix` and `sounds_suffix` are added. An empty string means no sound.

## Example
```NVGT
#include "menu.nvgt"

void main() {
	show_window("Menu sounds");
	menu m;
	m.sounds_prefix = "sounds/menu_";
	m.sounds_suffix = ".ogg";
	m.click_sound = "click"; // Plays sounds/menu_click.ogg.
	m.select_sound = "select";
	m.edge_sound = "edge";
	m.open_sound = "open";
	m.close_sound = "close";
	m.intro_text = "Main menu";
	m.add_items({"Play", "Exit"});
	m.run();
	wait(500); // Let the last sound be heard before the program ends.
}
```
