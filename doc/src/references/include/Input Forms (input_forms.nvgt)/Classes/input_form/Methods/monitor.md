# monitor
Processes one frame of form input (non-blocking).

`dictionary@ input_form::monitor();`

## Returns:
dictionary@: null if waiting for input, an empty dictionary if the user pressed Cancel, or a dictionary with results if OK was pressed and validation passed.

## Remarks:
Use this method in a custom game loop when you need to process other events alongside the form. The form will be automatically set up on the first call.

## Example:

```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Monitor Example");
	input_form form("Enter Name");
	form.add_text_field("name", "Name", "", true);
	
	dictionary@ result = null;
	while (@result == null) {
		wait(5);
		@result = form.monitor();
		// Process other game events here
	}
	
	if (form.user_canceled) {
		alert("Canceled", "Operation canceled.");
	} else {
		alert("Hello", "Hello, " + string(result["name"]) + "!");
	}
}
```
