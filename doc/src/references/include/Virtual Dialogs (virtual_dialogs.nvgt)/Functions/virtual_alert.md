# virtual_alert
Displays a simple alert dialog with an OK button.

`int virtual_alert(const string title, const string text, const bool can_cancel = false, const int flags = 0);`

## Arguments:
* const string title: the title of the dialog window.
* const string text: the message to display (spoken aloud).
* const bool can_cancel = false: if true, adds a Cancel button.
* const int flags = 0: reserved for future use.

## Returns:
int: the button index that was pressed (1 for OK, -1 for Cancel).

## Remarks:
This is a convenience wrapper that creates a temporary `virtual_dialogs` object internally.

## Example:

```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	virtual_alert("Information", "The operation completed successfully.");
}
```
