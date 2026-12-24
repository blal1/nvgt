# get_item_name
Returns the name that was given to an item when it was added.

`string dynamic_menu::get_item_name(int menu_item);`

## Arguments:
* int menu_item: the position of the item, starting from 1.

## Returns:
string: the name, or an empty string if the item has none or doesn't exist.

## Example
```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Item names");
	bool saved_game = file_exists("game.sav");
	dynamic_menu m;
	if (saved_game) m.add_item_tts("Continue", "continue");
	m.add_item_tts("New game", "new");
	m.add_item_tts("Exit", "exit");
	string choice = m.get_item_name(m.run("Main menu", true));
	// The names are the same whether or not there is a saved game. If escape was pressed, choice is empty.
	if (choice == "continue") alert("Game", "Welcome back.");
	else if (choice == "new") alert("Game", "Welcome.");
}
```
