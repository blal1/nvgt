# add_item
Add an item to the menu.

`int menu::add_item(const string&in text, const string&in id = "", int position = -1);`

## Arguments:
* const string&in text: the text of the item to add to the menu.
* const string&in id = "": the ID of the item. Use this to identify items without relying on position.
* int position = -1: the position to insert the new item at (-1 = end of menu).

## Returns:
int: the position of the new item in the menu, or -1 if the item could not be added.

## Example
```nvgt
#include "menu.nvgt"

void main() {
	menu m;
	m.add_item("Easy", "difficulty_easy");
	m.add_item("Normal", "difficulty_normal");
	m.add_item("Hard", "difficulty_hard");
	m.add_item("Insane", "difficulty_insane", 2);  // Insert at position 2 (before Hard)

	if (m.run() >= 0)
		alert("Selected", "ID: " + m.selected_item_id);
}
```
