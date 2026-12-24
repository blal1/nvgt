# set_keyboard_echo
Sets what is spoken as the user types in one input box.

`bool audio_form::set_keyboard_echo(int control_index, int keyboard_echo);`

## Arguments:
* int control_index: the index of the control to modify.
* int keyboard_echo: the keyboard echo mode to use (see `text_entry_speech_flags`).

## Returns:
bool: true if the keyboard echo was successfully set, false otherwise.

## Remarks:
The user can still change the mode with F2, which affects every control on the form. To set the mode for the whole form, call `set_default_keyboard_echo`.
