# add_number_field
Adds an input box that only accepts digits.

`bool input_form::add_number_field(string name, string label, int default_value = -1, bool required = false);`

## Arguments:
* string name: the key of the field in the dictionary of results.
* string label: the caption of the input box.
* int default_value = -1: the initial number. With a negative number the field is empty.
* bool required = false: must a number be entered?

## Returns:
bool: true if the field was added.

## Remarks:
The result is a double, which you can convert to an integer as in the example. If the field isn't required and the user leaves it empty, the result is 0.

Negative numbers and decimals can't be entered. The size of the number isn't limited, so check it yourself.

## Example
```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Age");
	input_form form("Your age");
	form.add_number_field("age", "&Age", -1, true);
	dictionary@ result = form.run();
	if (!form.user_canceled) alert("Result", "You are " + int(result["age"]) + " years old.");
}
```
