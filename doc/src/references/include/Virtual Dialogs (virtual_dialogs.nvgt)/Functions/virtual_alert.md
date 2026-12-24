# virtual_alert
Displays a message with an OK button.

`int virtual_alert(const string title, const string text, const bool can_cancel = false, const int flags = 0);`

## Arguments:
* const string title: the title of the dialog.
* const string text: the message, which is spoken.
* const bool can_cancel = false: should there be a cancel button too?
* const int flags = 0: ignored.

## Returns:
int: 1 if OK was pressed, 2 if the cancel button was pressed, or -1 if escape was pressed.

## Remarks:
Escape works even if `can_cancel` is false. To find out whether the user agreed, compare the result with 1.

## Example
```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	show_window("Alert");
	if (virtual_alert("Danger", "You are entering the haunted forest.", true) == 1)
		virtual_alert("Forest", "You are very brave.");
}
```
