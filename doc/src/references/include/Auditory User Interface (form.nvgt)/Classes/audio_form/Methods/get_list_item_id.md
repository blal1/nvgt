# get_list_item_id
Returns the ID of a list item.

`string audio_form::get_list_item_id(int control_index, int list_index);`

## Arguments:
* int control_index: the index of the list.
* int list_index: the index of the item, starting from 0.

## Returns:
string: the ID given to `add_list_item`, or an empty string if the item has none or doesn't exist.
