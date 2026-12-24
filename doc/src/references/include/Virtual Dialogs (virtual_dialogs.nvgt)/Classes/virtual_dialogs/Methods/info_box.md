# info_box
Displays a text that the user can read line by line.

`bool virtual_dialogs::info_box(const string title, const string label, const string text);`

## Arguments:
* const string title: the title of the dialog.
* const string label: the caption of the text.
* const string text: the text itself, which can have several lines.

## Returns:
bool: true if the user closed the dialog with enter or the close button, false if they pressed escape.

## Remarks:
See `virtual_info_box` for the equivalent function and an example.
