# set_checkbox_mark
Sets the state of a checkbox.

`bool audio_form::set_checkbox_mark(int control_index, bool checked);`

## Arguments:
* int control_index: the index of the checkbox.
* bool checked: true to check it, false to uncheck it.

## Returns:
bool: true if the operation was successful, false otherwise.

## Remarks:
This also works on read only checkboxes. Nothing is spoken and the event callback isn't called.
