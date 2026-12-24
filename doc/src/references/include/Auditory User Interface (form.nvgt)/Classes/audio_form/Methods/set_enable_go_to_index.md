# set_enable_go_to_index
Sets whether the user can open the go to dialog with control+g in an input box or list.

`bool audio_form::set_enable_go_to_index(int control_index, bool enabled);`

## Arguments:
* int control_index: the index of the control.
* bool enabled: can the dialog be opened?

## Returns:
bool: true on success, false otherwise.

## Remarks:
This is allowed by default. The dialog asks for the line and column in an input box, or for the number of the item in a list. The numbers start from 1. While it's open, `monitor` handles it in place of the form, and the `utility_form` property isn't null.
