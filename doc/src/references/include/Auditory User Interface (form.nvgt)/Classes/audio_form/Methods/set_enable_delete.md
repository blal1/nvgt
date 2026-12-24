# set_enable_delete
Sets whether the user can delete text in an input box.

`bool audio_form::set_enable_delete(int control_index, bool enabled);`

## Arguments:
* int control_index: the index of the input box.
* bool enabled: can the user delete text?

## Returns:
bool: true on success, false otherwise.

## Remarks:
Deleting is allowed by default. If it's turned off, the user can still type, but backspace and delete only speak the message chosen with `set_delete_disabled_message`.
