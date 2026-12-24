# kb_echo_update_callback
The function that is called before the keyboard echo changes, or null.

`kb_echo_update_callback@ audio_form::kb_echo_update_callback;`

## Remarks:
Use `set_keyboard_echo_update_callback` to set it, and assign null to this property to remove it.

The related `int default_echo_flag` property is the echo mode that new controls of the form get. Change it with `set_default_keyboard_echo`.
