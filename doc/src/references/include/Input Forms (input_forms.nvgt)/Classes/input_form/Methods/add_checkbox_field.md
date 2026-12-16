# add_checkbox_field
Adds a checkbox field to the form.

`bool input_form::add_checkbox_field(string name, string label, bool default_value = false, bool required = false, bool require_check = true);`

## Arguments:
* string name: unique identifier for this field (used as dictionary key in results).
* string label: label displayed to the user.
* bool default_value = false: initial checked state.
* bool required = false: if true, validation is applied.
* bool require_check = true: if required is true and this is true, the box must be checked; if false, the box must be unchecked.

## Returns:
bool: true if the field was added successfully.

## Remarks:
The result in the dictionary will be a boolean value.

## Example:

```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Terms");
	input_form form("Terms and Conditions");
	form.description = "Please read and accept our terms.";
	form.add_checkbox_field("accept", "I accept the terms and conditions", false, true, true);
	
	dictionary@ result = form.run();
	if (!form.user_canceled && bool(result["accept"])) {
		alert("Success", "Thank you for accepting!");
	}
}
```
