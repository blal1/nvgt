# description
An optional description spoken when the form opens.

`string input_form::description;`

## Remarks:
If set, this text is spoken when the form is first displayed. Use this to provide instructions or context for the user.

## Example:

```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Form with Description");
	input_form form("Survey");
	form.description = "Please answer the following questions about your experience.";
	form.add_choice_field("rating", "How would you rate us?", {"Excellent", "Good", "Fair", "Poor"}, true);
	form.run();
}
```
