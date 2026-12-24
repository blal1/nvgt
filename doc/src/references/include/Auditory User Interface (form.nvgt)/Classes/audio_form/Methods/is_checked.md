# is_checked
Returns the state of a checkbox.

`bool audio_form::is_checked(int control_index);`

## Arguments:
* int control_index: the index of the checkbox to query.

## Returns:
bool: true if the checkbox is checked, false if it isn't or if there was an error.

## Remarks:
This only works on checkboxes. For the items of a multiselect list, use `is_list_item_checked`.
