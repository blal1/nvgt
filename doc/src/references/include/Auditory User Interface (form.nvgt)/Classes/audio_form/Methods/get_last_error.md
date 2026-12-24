# get_last_error
Returns the result of the last operation on this form.

`int audio_form::get_last_error();`

## Returns:
int: one of the `audioform_errorcodes` constants, `form_error_none` if the last operation succeeded.

## Remarks:
Forms don't throw exceptions for ordinary mistakes, they set this error instead. Almost every method resets it, including those that only return information, so call this directly after the method you want to check.

## Example
```NVGT
#include "form.nvgt"

void main() {
	audio_form f;
	f.create_window();
	int button = f.create_button("Test");
	if (!f.set_progress(button, 50)) {
		if (f.get_last_error() == form_error_invalid_control) alert("Error", "That isn't a progress bar.");
	}
}
```
