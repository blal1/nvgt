# message_box
Displays a dialog with custom buttons.

`int virtual_dialogs::message_box(const string title, const string caption, string[]@ buttons, int flags = 0);`

## Arguments:
* const string title: the title of the dialog window.
* const string caption: the message to display (spoken aloud).
* string[]@ buttons: array of button labels. Prefix with ` to make it the primary (default) button, or ~ for the cancel button.
* int flags = 0: reserved for future use.

## Returns:
int: the index of the pressed button (1-based), or -1 if the dialog was canceled without selecting a button.

## Remarks:
Button label prefixes:
* `` ` `` (backtick): Makes this the primary button (pressed with Enter)
* `~`: Makes this the cancel button (pressed with Escape)

## Example:

```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	virtual_dialogs vd;
	
	string[] buttons = {"`Save", "Don't Save", "~Cancel"};
	int result = vd.message_box("Unsaved Changes", "You have unsaved changes. What would you like to do?", buttons);
	
	if (result == 1) {
		// Save
	} else if (result == 2) {
		// Don't save
	}
	// result == 3 or -1: Cancel
}
```
