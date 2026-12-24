# set_default_keyboard_echo
Sets what is spoken as the user types, for the whole form.

`bool audio_form::set_default_keyboard_echo(int keyboard_echo, bool update_controls = true);`

## Arguments:
* int keyboard_echo: the keyboard echo mode to use (see `text_entry_speech_flags`).
* bool update_controls = true: should the mode also be applied to the controls that already exist? If this is false, only those created from now on use it.

## Returns:
bool: true if the echo was successfully set, false otherwise.

## Remarks:
This is called for you when the user presses F2 or shift+f2 in an input box. If a callback was set with `set_keyboard_echo_update_callback`, it's called first and can refuse the change, in which case false is returned.

This only concerns one form. For the initial echo mode of all new forms, set the `audioform_keyboard_echo` global variable.
