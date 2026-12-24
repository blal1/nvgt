# add_multiple_items
Adds several spoken items at once.

`int[] dynamic_menu::add_multiple_items(string[][] items);`

## Arguments:
* string[][] items: an array of items, each of which is itself an array containing the text and optionally the name.

## Returns:
int[]: the positions of the new items, or -1 for each of them if the menu is running.

## Remarks:
Every inner array must contain at least the text, otherwise an exception is thrown.

## Example
```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Multiple items");
	dynamic_menu m;
	string[][] items = {
		{"Start game", "start"},
		{"Load game", "load"},
		{"Options"},
		{"Exit", "exit"}
	};
	m.add_multiple_items(items);
	int result = m.run("Main menu", true);
	if (result > 0) alert("Name", m.get_item_name(result));
}
```
