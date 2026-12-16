# add_choice_field
Adds a selection list field to the form.

`bool input_form::add_choice_field(string name, string label, string[] choices, bool required = false);`

## Arguments:
* string name: unique identifier for this field (used as dictionary key in results).
* string label: label displayed to the user.
* string[] choices: array of options to choose from.
* bool required = false: if true, an option must be selected to submit.

## Returns:
bool: true if the field was added successfully.

## Remarks:
The result in the dictionary will be the selected string value.

## Example:

```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Survey");
	input_form form("Quick Survey");
	form.add_choice_field("color", "Favorite color", {"Red", "Green", "Blue", "Yellow"}, true);
	form.add_choice_field("food", "Favorite food", {"Pizza", "Burger", "Sushi", "Salad"}, true);
	
	dictionary@ result = form.run();
	if (!form.user_canceled) {
		alert("Results", "Color: " + string(result["color"]) + ", Food: " + string(result["food"]));
	}
}
```
