# virtual_dialogs
Class providing accessible dialog box functionality using audio forms.

`virtual_dialogs();`

## Remarks:
This class provides methods for displaying various types of dialogs. It manages window creation and cleanup automatically, handling cases where a window may or may not already exist.

For simple use cases, consider using the global convenience functions instead (`virtual_alert`, `virtual_question`, etc.).

## Example:

```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	virtual_dialogs vd;
	
	int result = vd.question("Confirm", "Save changes before exiting?", true);
	
	if (result == 1) { // Yes
		// Save changes
		vd.alert("Saved", "Changes have been saved.");
	} else if (result == 2) { // No
		// Don't save
		vd.alert("Info", "Changes discarded.");
	}
	// result == -1 means canceled
}
```
