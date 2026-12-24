# add_item
Adds an item to the menu.

`int menu::add_item(const string&in text, const string&in id = "", int position = -1);`

## Arguments:
* const string&in text: the text of the item.
* const string&in id = "": the ID of the item, a string that the user never hears. Use this to identify items without relying on their position or text.
* int position = -1: the position at which to insert the new item, starting from 0, or -1 for the end of the menu.

## Returns:
int: the position of the new item in the menu, or -1 if the item could not be added.

## Example
```NVGT
#include "menu.nvgt"

void main() {
	show_window("Difficulty");
	menu m;
	m.intro_text = "Difficulty";
	m.add_item("Easy", "difficulty_easy");
	m.add_item("Hard", "difficulty_hard");
	m.add_item("Normal", "difficulty_normal", 1); // Insert between easy and hard.
	if (m.run() >= 0)
		alert("Selected", "ID: " + m.selected_item_id);
}
```
