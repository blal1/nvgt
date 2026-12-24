# run
Opens the form and waits until the user submits or cancels it.

`dictionary@ input_form::run();`

## Returns:
dictionary@: the results, with the names of the fields as keys, or an empty dictionary if the user canceled.

## Remarks:
Check `user_canceled` before using the results. The type of each result depends on the field: string for text and choices, double for numbers and bool for checkboxes. Convert them as in `string(result["name"])`.

## Example
```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Contact");
	input_form form("Contact information");
	form.add_text_field("email", "&Email", "", true);
	dictionary@ result = form.run();
	if (form.user_canceled) alert("Canceled", "Nothing was submitted.");
	else alert("Submitted", "Email: " + string(result["email"]));
}
```
