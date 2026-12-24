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
In this version of the include the changes are applied to the control that was created last on the form, whichever index you pass. This method therefore only works if you call it before creating another control after the list. It's simpler to pass both settings to `create_list`.
