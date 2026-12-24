# reset
Removes all the items from the menu, and optionally restores the default settings.

`void menu::reset(bool reset_settings = false);`

## Arguments:
* bool reset_settings = false: if this is true, the texts, sounds, pack and options of the menu go back to their defaults too.

## Remarks:
This makes it possible to use one object for all the menus of a game: set the sounds once, then call `reset()` and add new items for each menu. In that case, also set the new `intro_text`, and set `automatic_intro` to true because it became false when the previous menu was introduced.

If `first_letter_navigation` is false, it stays that way unless `reset_settings` is true. If you set it to true to turn digits off, set it again after a reset. The callbacks and `user_data` are kept even if `reset_settings` is true.

## Example
```NVGT
#include "menu.nvgt"

menu m;

int show_menu(string title, string[]@ items) {
	m.reset();
	m.intro_text = title;
	m.automatic_intro = true;
	m.add_items(items);
	return m.run();
}

void main() {
	show_window("Reusing a menu");
	m.wrap = true; // Applies to every menu.
	while (true) {
		int choice = show_menu("Main menu", {"Play", "Exit"});
		if (choice != 0) return;
		show_menu("Level", {"Easy", "Hard"});
	}
}
```
