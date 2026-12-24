# delete_list_selections
Deletes the selected items from a list.

`bool audio_form::delete_list_selections(int control_index, bool reset_cursor = true, bool speak_deletion_status = true);`

## Arguments:
* int control_index: the index of the list to delete items from.
* bool reset_cursor = true: if this is true, the cursor is taken off the list, so that no item is focused. If it's false, the cursor keeps its position, or moves to the last item if the list has become shorter than that.
* bool speak_deletion_status = true: should the deletion and the item that is now focused be spoken? If several items are deleted, only their number is spoken.

## Returns:
bool: true if the control is a list, false otherwise.

## Remarks:
Despite its name, this method doesn't uncheck items, it removes them from the list. The items are those that `get_list_selections` returns: the checked items, or the focused one if nothing is checked or the list isn't a multiselect one.

If this might delete every item, leave `reset_cursor` set to true. Otherwise the cursor is left at position 0 of an empty list, and an exception is thrown if `speak_deletion_status` is also true.
