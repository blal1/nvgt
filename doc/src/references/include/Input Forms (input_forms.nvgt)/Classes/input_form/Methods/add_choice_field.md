# add_choice_field
Adds a list from which the user chooses one item.

`bool input_form::add_choice_field(string name, string label, string[] choices, bool required = false);`

## Arguments:
* string name: the key of the field in the dictionary of results.
* string label: the caption of the list.
* string[] choices: the items.
* bool required = false: must an item be chosen? This makes no difference in practice, because the first item is always chosen to begin with.

## Returns:
bool: true if the field was added.

## Remarks:
The result is a string, the text of the chosen item.

The array must not be empty, otherwise the form can't be submitted.

If it matters that the user makes a conscious choice, let the first item be something like "Please choose" and check for it afterwards.

## Example
```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Survey");
	input_form form("Quick survey");
	form.add_choice_field("color", "Favorite &color", {"Red", "Green", "Blue", "Yellow"});
	form.add_choice_field("food", "Favorite &food", {"Pizza", "Burger", "Sushi", "Salad"});
	dictionary@ result = form.run();
	if (!form.user_canceled) alert("Results", "Color: " + string(result["color"]) + ", food: " + string(result["food"]));
}
```
