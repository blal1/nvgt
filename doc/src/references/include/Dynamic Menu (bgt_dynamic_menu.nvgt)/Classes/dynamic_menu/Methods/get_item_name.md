# get_item_name
Gets the name identifier of a menu item.

`string dynamic_menu::get_item_name(int menu_item);`

## Arguments:
* int menu_item: the 1-based index of the item.

## Returns:
string: the name assigned to the item, or empty string if invalid index.

## Example:

```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Item Names");
	
	dynamic_menu m;
	m.add_item_tts("Start", "action_start");
	m.add_item_tts("Exit", "action_exit");
	
	int choice = m.run("Menu", true);
	
	if (choice > 0) {
		string name = m.get_item_name(choice);
		if (name == "action_exit") {
			exit();
		}
	}
}
```
