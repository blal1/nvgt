# kb_echo_update_callback
The signature of a function that is called when the keyboard echo mode of a form is about to change.

`funcdef bool kb_echo_update_callback(audio_form@ f, int echo);`

## Arguments:
* audio_form@ f: the form concerned.
* int echo: the new mode (see `text_entry_speech_flags`).

## Returns:
bool: true to accept the change, false to refuse it.

## Remarks:
See `audio_form::set_keyboard_echo_update_callback` for an example.
