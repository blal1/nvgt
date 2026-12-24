# input_box
Asks the user for a line of text.

`string virtual_dialogs::input_box(const string title, const string text, const string default_text = "", const int flags = 0);`

## Arguments:
* const string title: the title of the dialog.
* const string text: the caption of the input box.
* const string default_text = "": the initial text.
* const int flags = 0: ignored.

## Returns:
string: the text that the user entered, or an empty string if they canceled.

## Remarks:
There is no way to tell the difference between a user who canceled and one who entered nothing.

See `virtual_input_box` for the equivalent function and an example.
