# virtual_message_box
Displays a dialog with custom buttons.

`int virtual_message_box(const string title, const string caption, string[]@ buttons, const int flags = 0);`

## Arguments:
* const string title: the title of the dialog window.
* const string caption: the message to display (spoken aloud).
* string[]@ buttons: array of button labels.
* const int flags = 0: reserved for future use.

## Returns:
int: the index of the pressed button (1-based), or -1 if the dialog was canceled.

## Remarks:
Prefix button labels with ` (backtick) to make it the primary button, or ~ to make it the cancel button.

## Example:

```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	string[] options = {"`Retry", "Skip", "~Abort"};
	int result = virtual_message_box("Error", "An error occurred. What would you like to do?", options);
	
	if (result == 1) {
		// Retry
	} else if (result == 2) {
		// Skip
	}
}
```
