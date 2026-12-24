# virtual_dialogs
A class that contains all the virtual dialogs.

`virtual_dialogs();`

## Remarks:
The global functions, such as `virtual_alert`, each create an object of this class for you, and are shorter to write. The class allows you to use one object for several dialogs, or to extend it with your own.

## Example
```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	show_window("Virtual dialogs");
	virtual_dialogs dialogs;
	int result = dialogs.question("Exit", "Save changes before exiting?", true);
	if (result == 1) dialogs.alert("Saved", "Your changes have been saved.");
	else if (result == 2) dialogs.alert("Not saved", "Your changes have been discarded.");
	else dialogs.alert("Exit", "The game goes on."); // Cancel button or escape.
}
```
