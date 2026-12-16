# virtual_input_box
Displays a dialog for text input.

`string virtual_input_box(const string title, const string text, const string default_text = "", const int flags = 0);`

## Arguments:
* const string title: the title of the dialog window.
* const string text: the prompt label for the input field.
* const string default_text = "": initial text in the input field.
* const int flags = 0: reserved for future use.

## Returns:
string: the text entered by the user, or an empty string if canceled.

## Example:

```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	string filename = virtual_input_box("Save As", "Enter filename:", "untitled.txt");
	
	if (filename != "") {
		// Save the file
	}
}
```
