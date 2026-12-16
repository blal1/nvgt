# add_number_field
Adds a numeric input field to the form.

`bool input_form::add_number_field(string name, string label, int default_value = -1, bool required = false);`

## Arguments:
* string name: unique identifier for this field (used as dictionary key in results).
* string label: label displayed to the user.
* int default_value = -1: initial value (-1 means empty).
* bool required = false: if true, the field must contain a valid number to submit.

## Returns:
bool: true if the field was added successfully.

## Remarks:
This field only accepts digit characters (0-9). The result in the dictionary will be a floating-point number.

## Example:

```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Age Form");
	input_form form("Enter Age");
	form.add_number_field("age", "Your age", -1, true);
	
	dictionary@ result = form.run();
	if (!form.user_canceled) {
		int age = int(result["age"]);
		alert("Result", "You are " + age + " years old.");
	}
}
```
