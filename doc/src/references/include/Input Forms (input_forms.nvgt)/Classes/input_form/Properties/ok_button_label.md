# ok_button_label
The caption of the OK button.

`string input_form::ok_button_label;`

## Remarks:
The default is "&ok", which means that alt+o moves to the button. Choose another caption if a field uses the same letter.

## Example
```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Feedback");
	input_form form("Feedback");
	form.ok_button_label = "&Send";
	form.cancel_button_label = "&Go back";
	form.add_text_field("message", "&Message", "", true);
	form.run();
}
```
