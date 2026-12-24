# message_box
Displays a message with buttons of your choice.

`int virtual_dialogs::message_box(const string title, const string caption, string[]@ buttons, int flags = 0);`

## Arguments:
* const string title: the title of the dialog.
* const string caption: the message, which is spoken.
* string[]@ buttons: the captions of the buttons (see remarks).
* int flags = 0: ignored.

## Returns:
int: the number of the button that was pressed, starting from 1. If the user pressed escape, this is the number of the button marked with a tilde, or -1 if there is none.

## Remarks:
A caption can begin with a character that isn't spoken:
* A tilde (`~`) marks the button that escape presses.
* A backtick marks the primary button. This is accepted for compatibility with the built-in `message_box`, but makes no difference here: the first button always has the focus at the beginning, and enter presses the focused button.

The caption can also contain an ampersand to give the button a shortcut, as in `audio_form::create_button`.

See `virtual_message_box` for the equivalent function and an example.
