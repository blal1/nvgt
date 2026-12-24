# get_list_selections
Returns the selected items of a list, whether or not it's a multiselect one.

`int[]@ audio_form::get_list_selections(int control_index);`

## Arguments:
* int control_index: the index of the list to query.

## Returns:
int[]@: the indexes of the selected items (see remarks). The array is empty if nothing is selected or if there was an error.

## Remarks:
In a multiselect list the selected items are those that are checked. If none is, or if the list isn't a multiselect one, the focused item is returned as the only element. This way the user can act on a single item without checking it first.

If you only want checked items, use `get_checked_list_items`.
