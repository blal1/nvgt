# virtual_input_box
Asks the user for a line of text.

`string virtual_input_box(const string title, const string text, const string default_text = "", const int flags = 0);`

## Arguments:
* const string title: the title of the dialog.
* const string text: the caption of the input box.
* const string default_text = "": the initial text.
* const int flags = 0: ignored.

## Returns:
string: the text that the user entered, or an empty string if they canceled.

## Remarks:
There is no way to tell the difference between a user who canceled and one who entered nothing.

## Example
```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	show_window("Input box");
	string name = virtual_input_box("New character", "Name", "Hero");
	if (name.empty()) return;
	virtual_alert("New character", name + " is ready for adventure.");
}
```
