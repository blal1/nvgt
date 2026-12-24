# add_checkbox_field
Adds a checkbox to the form.

`bool input_form::add_checkbox_field(string name, string label, bool default_value = false, bool required = false, bool require_check = true);`

## Arguments:
* string name: the key of the field in the dictionary of results.
* string label: the caption of the checkbox.
* bool default_value = false: the initial state.
* bool required = false: if this and `require_check` are true, the form can only be submitted when the box is checked.
* bool require_check = true: set this to false to cancel the effect of `required`.

## Returns:
bool: true if the field was added.

## Remarks:
The result is a bool.

There is no way to require that a box be unchecked.

## Example
```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Terms");
	input_form form("Terms and conditions");
	form.description = "Please accept our terms to continue.";
	form.invalid_input_message = "You must accept the terms.";
	form.add_checkbox_field("accept", "I &accept the terms and conditions", false, true);
	form.run();
	if (!form.user_canceled) alert("Success", "Thank you for accepting!");
}
```
