# ok_button_label
The text displayed on the OK button.

`string input_form::ok_button_label;`

## Remarks:
Defaults to "&ok". The ampersand indicates the keyboard shortcut (Alt+O).

## Example:

```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Custom Buttons");
	input_form form("Confirm Action");
	form.ok_button_label = "&Submit";
	form.cancel_button_label = "&Go Back";
	form.add_checkbox_field("confirm", "I confirm this action", false, true);
	form.run();
}
```
