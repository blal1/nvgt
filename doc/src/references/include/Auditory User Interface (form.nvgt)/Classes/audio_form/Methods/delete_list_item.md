# delete_list_item
Removes an item from a list.

`bool audio_form::delete_list_item(int control_index, int list_index, bool reset_cursor = true, bool speak_deletion_status = true);`

## Arguments:
* int control_index: the index of the list to remove the item from.
* int list_index: the index of the item to remove.
* bool reset_cursor = true: if this is true, the cursor is taken off the list, so that no item is focused. If it's false and the cursor was on the deleted item or after it, it moves to the previous item.
* bool speak_deletion_status = true: should the text of the deleted item and of the item that is now focused be spoken?

## Returns:
bool: true if the item was successfully deleted, false otherwise.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Inventory");
	audio_form f;
	f.create_window("Inventory", false);
	int items = f.create_list("&Items");
	f.add_list_item(items, "Sword");
	f.add_list_item(items, "Shield");
	f.add_list_item(items, "Potion");
	int drop = f.create_button("&Drop", true);
	int close = f.create_button("Close", false, true);
	f.focus(items);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
		if (f.is_pressed(drop)) {
			int position = f.get_list_position(items);
			if (position < 0) speak("Nothing to drop");
			else f.delete_list_item(items, position, false);
		}
	}
}
```
