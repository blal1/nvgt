# Input Forms
This include provides a high-level system for creating user input forms using audio forms. It makes it simple to request various types of data from users in an accessible, easy-to-navigate interface. The system is extensible, allowing you to create custom field types.

`#include "input_forms.nvgt"`

## Example

```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Registration Form");
	
	input_form form("Register");
	form.add_text_field("username", "Username", "", true);
	form.add_text_field("password", "Password", "", true, true);
	form.add_number_field("age", "Age", -1, true);
	form.add_checkbox_field("newsletter", "Subscribe to newsletter", false);
	form.add_choice_field("country", "Country", {"USA", "UK", "Canada", "Other"}, true);
	
	dictionary@ result = form.run();
	
	if (form.user_canceled) {
		alert("Canceled", "Registration was canceled.");
	} else {
		string msg = "Registration successful!\n";
		msg += "Username: " + string(result["username"]) + "\n";
		msg += "Age: " + int(result["age"]) + "\n";
		alert("Success", msg);
	}
}
```

## Features
* Text input fields (with optional password masking and character restrictions)
* Numeric input fields
* Checkboxes
* Choice/selection lists
* Required field validation
* Extensible with custom field types

## Remarks
The input_form class uses an audio_form internally. When `run()` is called, it displays a dialog with all the configured fields plus OK and Cancel buttons. If validation fails (required fields not filled), the user is notified and focused on the invalid field.

Results are returned as a dictionary with field names as keys.
