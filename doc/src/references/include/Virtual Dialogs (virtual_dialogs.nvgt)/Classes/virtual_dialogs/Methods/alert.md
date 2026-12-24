# alert
Displays a message with an OK button.

`int virtual_dialogs::alert(const string title, const string text, const bool can_cancel = false, const int flags = 0);`

## Arguments:
* const string title: the title of the dialog.
* const string text: the message, which is spoken.
* const bool can_cancel = false: should there be a cancel button too?
* const int flags = 0: ignored.

## Returns:
int: 1 if OK was pressed, 2 if the cancel button was pressed, or -1 if escape was pressed.

## Remarks:
Escape works even if `can_cancel` is false. To find out whether the user agreed, compare the result with 1.

See `virtual_alert` for the equivalent function and an example.
