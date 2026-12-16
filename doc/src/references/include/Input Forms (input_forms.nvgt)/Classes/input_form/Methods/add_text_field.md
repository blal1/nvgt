# add_text_field
Adds a text input field to the form.

`bool input_form::add_text_field(string name, string label, string default_value = "", bool required = false, bool secure = false, string disallowed_chars = "");`

## Arguments:
* string name: unique identifier for this field (used as dictionary key in results).
* string label: label displayed to the user.
* string default_value = "": initial value of the field.
* bool required = false: if true, the field must have content to submit.
* bool secure = false: if true, characters are masked (password field).
* string disallowed_chars = "": characters that cannot be typed in this field.

## Returns:
bool: true if the field was added successfully.

## Example:

```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Login");
	input_form form("Login");
	form.add_text_field("user", "Username", "", true);
	form.add_text_field("pass", "Password", "", true, true);
	
	dictionary@ result = form.run();
	if (!form.user_canceled) {
		// Process login
	}
}
```
