# Input Forms
This include asks the user for several pieces of information in one dialog, with very little code. You describe the fields, and the include creates the controls, checks that required fields are filled in, and gives you the results in a dictionary.

`#include "input_forms.nvgt"`

## Example
```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Registration");
	input_form form("Register");
	form.add_text_field("username", "&Username", "", true);
	form.add_text_field("password", "&Password", "", true, true);
	form.add_number_field("age", "&Age", -1, true);
	form.add_choice_field("country", "C&ountry", {"USA", "UK", "Canada", "Other"});
	form.add_checkbox_field("newsletter", "&Subscribe to the newsletter");
	form.ok_button_label = "OK";
	form.cancel_button_label = "Cancel";
	dictionary@ result = form.run();
	if (form.user_canceled) {
		alert("Canceled", "Nothing was registered.");
		return;
	}
	string text = "Username: " + string(result["username"]) + "\n";
	text += "Age: " + int(result["age"]) + "\n";
	text += "Country: " + string(result["country"]) + "\n";
	if (bool(result["newsletter"])) text += "The newsletter will be sent.";
	alert("Welcome", text);
}
```

## Remarks:
These types of fields are included:
* Text, optionally hidden or with restricted characters: `add_text_field`.
* Whole numbers: `add_number_field`.
* Checkboxes: `add_checkbox_field`.
* A choice from a list: `add_choice_field`.

Others can be added by extending the `input_field` class.

The user moves between the fields with tab, presses enter or the OK button to submit, and escape or the cancel button to give up. If a required field isn't filled in correctly, a message is spoken and the focus moves to the first such field.

The include is based on `audio_form`. Use that class directly if the controls depend on each other or if something should happen while the user is filling in the form.
