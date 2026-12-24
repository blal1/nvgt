# add_items
Adds several items to the end of the menu at once.

`void menu::add_items(const string[]@ item_list);`

## Arguments:
* const string[]@ item_list: the texts of the items.

## Remarks:
Items added this way have no ID. Identify them by their position.

## Example
```NVGT
#include "menu.nvgt"

void main() {
	show_window("Weapons");
	string[] weapons = {"Sword", "Bow", "Axe"};
	menu m;
	m.intro_text = "Choose a weapon";
	m.add_items(weapons);
	int choice = m.run();
	if (choice >= 0) alert("Weapon", weapons[choice]);
}
```
