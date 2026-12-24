# Menu Interface (menu.nvgt)
This include provides the `menu` class, with which you can create the menus of a game: a list of items that the user goes through with the arrow keys and chooses from with enter. It also has functions for a few menus that many games need.

`#include "menu.nvgt"`

* `menu`: the class for menus of your own.
* `yes_no()`: asks a question that is answered with yes or no.
* `choose_number()`: lets the user choose a number from a range.
* `learn_game_sounds_menu()`: a list of sounds that the user can listen to.

## Requirements
The include is based on form.nvgt and works on all platforms without a plugin. A menu speaks through the user's screen reader or, if there is none, a synthesizer.

Create a window with `show_window` first, because the menu needs the keyboard. `run()` and the functions above wait until the user is done. To keep other things going meanwhile, call `monitor()` in your own loop together with `wait(5)`, or set `background_callback`. Use a menu only in the main thread, where keyboard input arrives.

## Example
```NVGT
#include "menu.nvgt"

void main() {
	show_window("Example game");
	menu main_menu;
	main_menu.intro_text = "Main menu";
	main_menu.add_item("Start", "start");
	main_menu.add_item("Exit", "exit");
	while (true) {
		main_menu.automatic_intro = true;
		main_menu.run();
		if (main_menu.selected_item_id == "start") {
			int level = choose_number("Choose a level", 1, 10, 1);
			if (level > 0) alert("Game", "Level " + level + " would start now.");
		} else if (yes_no("Do you really want to exit?")) return;
	}
}
```
