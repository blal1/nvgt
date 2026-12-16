# invalid_input_message
The message spoken when validation fails.

`string input_form::invalid_input_message;`

## Remarks:
Defaults to "invalid input". This is spoken when the user tries to submit the form but a required field is not properly filled.

## Example:

```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Custom Error");
	input_form form("Login");
	form.invalid_input_message = "Please fill in all required fields.";
	form.add_text_field("user", "Username", "", true);
	form.run();
}
```
