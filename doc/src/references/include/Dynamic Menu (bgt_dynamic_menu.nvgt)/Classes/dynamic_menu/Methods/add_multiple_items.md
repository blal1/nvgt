# add_multiple_items
Adds multiple TTS menu items at once.

`int[] dynamic_menu::add_multiple_items(string[][] items);`

## Arguments:
* string[][] items: array of item arrays, where each sub-array contains [text] or [text, name].

## Returns:
int[]: array of 1-based positions for each added item.

## Example:

```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Multiple Items");
	
	dynamic_menu m;
	
	string[][] items = {
		{"Start Game", "start"},
		{"Load Game", "load"},
		{"Options"},
		{"Exit", "exit"}
	};
	
	m.add_multiple_items(items);
	
	int result = m.run("Main Menu", true);
}
```
