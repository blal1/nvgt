# question
Displays a yes/no question dialog.

`int virtual_dialogs::question(const string title, const string text, const bool can_cancel = false, const int flags = 0);`

## Arguments:
* const string title: the title of the dialog window.
* const string text: the question to ask (spoken aloud).
* const bool can_cancel = false: if true, adds a Cancel button.
* const int flags = 0: reserved for future use.

## Returns:
int: the button index that was pressed (1 for Yes, 2 for No, 3 for Cancel if present, -1 if dialog was closed).

## Example:

```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	virtual_dialogs vd;
	int result = vd.question("Exit", "Are you sure you want to exit?", true);
	
	if (result == 1) {
		// User chose Yes
		exit();
	}
}
```
