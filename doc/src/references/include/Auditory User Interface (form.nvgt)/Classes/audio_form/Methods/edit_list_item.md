# edit_list_item
Changes the text of a list item.

`bool audio_form::edit_list_item(int control_index, string new_option, int position);`

## Arguments:
* int control_index: the index of the list containing the item.
* string new_option: the new text of the item.
* int position: the index of the item, starting from 0.

## Returns:
bool: true if the text was successfully changed, false otherwise.

## Remarks:
The ID of the item and whether it's checked don't change, and nothing is spoken.
