# get_list_item
Returns the text of a list item.

`string audio_form::get_list_item(int control_index, int list_index);`

## Arguments:
* int control_index: the index of the list.
* int list_index: the index of the item, starting from 0.

## Returns:
string: the text of the item, or an empty string if there is no such item.

## Remarks:
To get the item on which the cursor is, pass the result of `get_list_position`. If the cursor isn't on an item the result is simply an empty string.
