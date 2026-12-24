# virtual_message_box
Displays a message with buttons of your choice.

`int virtual_message_box(const string title, const string caption, string[]@ buttons, const int flags = 0);`

## Arguments:
* const string title: the title of the dialog.
* const string caption: the message, which is spoken.
* string[]@ buttons: the captions of the buttons. Put a tilde (`~`) at the beginning of the one that escape should press.
* const int flags = 0: ignored.

## Returns:
int: the number of the button that was pressed, starting from 1. If the user pressed escape, this is the number of the button marked with a tilde, or -1 if there is none.

## Remarks:
See `virtual_dialogs::message_box` for more about the captions.

## Example
```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	show_window("Message box");
	string[] buttons = {"Save", "Don't save", "~Cancel"};
	int result = virtual_message_box("Unsaved changes", "Do you want to save your changes?", buttons);
	if (result == 1) virtual_alert("Result", "Saved.");
	else if (result == 2) virtual_alert("Result", "Discarded.");
	else virtual_alert("Result", "You continue to edit."); // Cancel or escape.
}
```
