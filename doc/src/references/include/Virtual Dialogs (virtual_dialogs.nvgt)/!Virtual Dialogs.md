# Virtual Dialogs
This include provides high-level accessible dialog boxes implemented using audio forms. These dialogs work without requiring a visible window and are fully accessible to screen reader users.

The module provides both a class-based interface (`virtual_dialogs`) and convenient global functions that mirror the standard NVGT dialog functions.

`#include "virtual_dialogs.nvgt"`

## Example

```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	// Use the global convenience functions
	int choice = virtual_question("Confirm", "Do you want to continue?", true);
	
	if (choice == 1) { // Yes
		string name = virtual_input_box("Name", "Enter your name:");
		if (name != "") {
			virtual_alert("Hello", "Hello, " + name + "!");
		}
	} else if (choice == 2) { // No
		virtual_alert("Goodbye", "See you later!");
	} else { // Canceled
		virtual_alert("Canceled", "Operation was canceled.");
	}
}
```

## Global Functions
* `virtual_alert`: Display a simple message with OK button
* `virtual_question`: Ask a yes/no question
* `virtual_input_box`: Get text input from the user
* `virtual_message_box`: Display a message with custom buttons
* `virtual_info_box`: Display a read-only text box with content

## Remarks
These dialogs are particularly useful when:
* Running in environments without a GUI window
* Building accessible applications for screen reader users
* Needing consistent dialog behavior across platforms

The dialogs support arrow key navigation between buttons and handle window creation/destruction automatically.
