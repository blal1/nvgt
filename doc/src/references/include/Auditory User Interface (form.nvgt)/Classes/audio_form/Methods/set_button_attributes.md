# set_button_attributes
Sets whether a button is the primary button and whether it's the cancel button.

`bool audio_form::set_button_attributes(int control_index, bool primary, bool cancel, bool overwrite = true);`

## Arguments:
* int control_index: the index of the button to update.
* bool primary: should this button be pressed when the user presses enter on a list or an input box?
* bool cancel: should this button be pressed when the user presses escape anywhere on the form?
* bool overwrite = true: if another button already has one of these roles, should this one take its place?

## Returns:
bool: true if the control is a button, false otherwise.

## Remarks:
If `overwrite` is false and another button has the role, nothing changes but this method still returns true. Use `get_default_button` and `get_cancel_button` to find out who has the roles.

To set both roles at once, see `set_default_controls`.
