# audioform_keyboard_echo
The keyboard echo mode of all forms that are created from now on (see `text_entry_speech_flags`).

`int audioform_keyboard_echo = textflag_characters;`

## Remarks:
When the user changes the mode with F2 in an input box, this variable is updated as well, so other forms use it too. If you save it when your game closes and restore it when it starts, the user's choice is remembered.
