# menu
This class gives you an easy way to create a typical menu based on the audio_form list control item, including some nice additional options such as navigation sounds, wrapping, and more.

`menu();`

## Remarks
The menu class wraps an `audio_form` internally, providing a simplified interface for creating navigation menus. Features include:
* Customizable navigation, selection, and edge sounds
* Optional intro text spoken when the menu opens
* Wrapping between first and last items
* First-letter navigation for quick item access
* Both blocking (`run()`) and non-blocking (`monitor()`) usage patterns
* Item IDs for identifying selections beyond index position

## Example
```nvgt
#include "menu.nvgt"

void main() {
	menu m;
	m.intro_text = "Main Menu";
	m.wrap = true;
	m.add_item("New Game", "new");
	m.add_item("Load Game", "load");
	m.add_item("Options", "options");
	m.add_item("Exit", "exit");

	int result = m.run(); // Blocking call
	if (result >= 0) {
		string selected_id = m.selected_item_id;
		if (selected_id == "new")
			alert("Info", "Starting new game...");
		else if (selected_id == "exit")
			exit();
	}
}
```

For non-blocking usage:
```nvgt
#include "menu.nvgt"

menu main_menu;

void main() {
	main_menu.intro_text = "Game";
	main_menu.add_item("Play");
	main_menu.add_item("Quit");

	while (true) {
		wait(5);
		if (!main_menu.monitor()) {
			if (main_menu.selected_item >= 0)
				alert("Selected", main_menu.get_item_name(main_menu.selected_item));
			break;
		}
	}
}
```