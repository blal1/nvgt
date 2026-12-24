# set_delete_disabled_message
Sets what is spoken when the user tries to delete text in an input box where this has been turned off with `set_enable_delete`.

`bool audio_form::set_delete_disabled_message(int control_index, string message);`

## Arguments:
* int control_index: the index of the input box.
* string message: the text to speak, or an empty string for silence.

## Returns:
bool: true on success, false otherwise.
