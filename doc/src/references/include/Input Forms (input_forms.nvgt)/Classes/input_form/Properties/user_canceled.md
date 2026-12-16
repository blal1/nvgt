# user_canceled
Indicates whether the user canceled the form.

`bool input_form::user_canceled;`

## Remarks:
This property is set to true when the user clicks Cancel or presses Escape. Check this after `run()` or when `monitor()` returns a non-null value.

## Example:

```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Cancel Check");
	input_form form("Test Form");
	form.add_text_field("data", "Enter something");
	
	dictionary@ result = form.run();
	
	if (form.user_canceled) {
		alert("Info", "You canceled the form.");
	}
}
```
