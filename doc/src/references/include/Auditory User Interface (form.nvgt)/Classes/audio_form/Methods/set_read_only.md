# set_read_only
Sets whether an input box or checkbox is read only.

`bool audio_form::set_read_only(int control_index, bool read_only);`

## Arguments:
* int control_index: the index of the input box or checkbox.
* bool read_only: true to prevent the user from changing the control, false to allow it.

## Returns:
bool: true on success, false otherwise.

## Remarks:
The user can still move to a read only control and read or copy its text, and your program can still change it.
