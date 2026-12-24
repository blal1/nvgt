# get_checked_list_items
Returns the items that are checked in a multiselect list.

`int[]@ audio_form::get_checked_list_items(int control_index);`

## Arguments:
* int control_index: the index of the list to query.

## Returns:
int[]@: the indexes of the checked items in ascending order. The array is empty if nothing is checked or if there was an error.

## Remarks:
On a list that isn't a multiselect one the error is `form_error_invalid_control`. `get_list_selections` works on both kinds of list, but returns the focused item when nothing is checked.
