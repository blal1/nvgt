# clear_list
Removes all the items from a list.

`bool audio_form::clear_list(int control_index);`

## Arguments:
* int control_index: the index of the list to clear.

## Returns:
bool: true if the list was successfully cleared, false otherwise.

## Remarks:
Nothing is spoken. The next item that you add receives the cursor, unless you pass false for the `focus_if_first` argument of `add_list_item`.
