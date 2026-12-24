# set_list_properties
Sets whether several items of a list can be checked, and whether the first and last items are repeated.

`bool audio_form::set_list_properties(int control_index, bool multiselect = false, bool repeat_boundary_items = false);`

## Arguments:
* int control_index: the index of the list.
* bool multiselect = false: can the user check several items?
* bool repeat_boundary_items = false: should the first or last item be spoken again if the user tries to move beyond it?

## Returns:
bool: true on success, false on failure.

## Remarks:
Both settings are always replaced. They can also be passed to `create_list`.
