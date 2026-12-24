# add_list_item
Adds an item to a list or tab panel.

1. `bool audio_form::add_list_item(int control_index, const string&in option, int position = -1, bool selected = false, bool focus_if_first = true);`
2. `bool audio_form::add_list_item(int control_index, const string&in option, string id, int position = -1, bool selected = false, bool focus_if_first = true);`

## Arguments (1):
* int control_index: the index of the list.
* const string&in option: the text of the item.
* int position = -1: the position at which to insert the item, starting from 0, or -1 to add it at the end.
* bool selected = false: should the item be checked? This is ignored if the list isn't a multiselect one.
* bool focus_if_first = true: if this is the only item in the list, should the cursor be placed on it?

## Arguments (2):
* int control_index: the index of the list.
* const string&in option: the text of the item.
* string id: a string of your choice that identifies the item. The user never hears it.
* int position = -1: the position at which to insert the item, starting from 0, or -1 to add it at the end.
* bool selected = false: should the item be checked? This is ignored if the list isn't a multiselect one.
* bool focus_if_first = true: if this is the only item in the list, should the cursor be placed on it?

## Returns:
bool: true if the item was successfully added, false otherwise. If the list already has its maximum number of items, the error is `form_error_list_full`.

## Remarks:
Inserting an item moves the following ones down; nothing is overwritten. The cursor keeps its position number, so if you insert an item before the cursor, it ends up on the previous item.

IDs are useful when the order of the items varies, or when their text is translated. Read them back with `get_list_item_id` and find an item from its ID with `get_list_index_by_id`.

If you pass false for `focus_if_first`, `get_list_position` returns -1 until the user presses down arrow, end or a letter, so your program must be ready for that.

## Example
```NVGT
#include "form.nvgt"

void main() {
	audio_form f;
	f.create_window();
	int people = f.create_list("People");
	f.add_list_item(people, "Samuel");
	f.add_list_item(people, "William", "will");
	f.add_list_item(people, "Edward", 0); // Before Samuel.
	string order;
	for (int i = 0; i < f.get_list_count(people); i++) order += f.get_list_item(people, i) + "\n";
	alert("Order", order); // Edward, Samuel, William.
}
```
