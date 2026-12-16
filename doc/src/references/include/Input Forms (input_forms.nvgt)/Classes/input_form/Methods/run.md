# run
Displays the form and waits for user completion.

`dictionary@ input_form::run();`

## Returns:
dictionary@: a dictionary containing field values keyed by field names, or an empty dictionary if the user canceled.

## Remarks:
This is a blocking method that displays the form and processes user input until the user clicks OK (and all validation passes) or Cancel. Check `user_canceled` to determine how the form was closed.

## Example:

```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Form Demo");
	input_form form("Contact Info");
	form.add_text_field("email", "Email", "", true);
	
	dictionary@ result = form.run();
	
	if (form.user_canceled) {
		alert("Canceled", "Form was canceled.");
	} else {
		alert("Submitted", "Email: " + string(result["email"]));
	}
}
```
