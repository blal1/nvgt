# input_form
Main class for creating and managing user input forms.

`input_form(string title, audio_form@ form = null);`

## Arguments:
* string title: the title of the form window.
* audio_form@ form = null: optional existing audio_form to use; if null, a new one is created.

## Remarks:
The input_form class wraps an audio_form to provide a simple interface for collecting user input. Add fields using the various `add_*` methods, then call `run()` to display the form and collect results.

## Example:

```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Simple Form");
	input_form form("Enter Your Name");
	form.add_text_field("name", "Name", "", true);
	
	dictionary@ result = form.run();
	
	if (!form.user_canceled) {
		alert("Hello", "Hello, " + string(result["name"]) + "!");
	}
}
```
