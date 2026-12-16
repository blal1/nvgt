# info_box
Displays a read-only text box with content.

`bool virtual_dialogs::info_box(const string title, const string label, const string text);`

## Arguments:
* const string title: the title of the dialog window.
* const string label: the label for the text area.
* const string text: the content to display in the text area.

## Returns:
bool: true if the Close button was pressed, false if canceled.

## Remarks:
This dialog displays multiline text in a read-only input box, allowing users to read and navigate through longer content.

## Example:

```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	virtual_dialogs vd;
	
	string license = "MIT License\n\nCopyright (c) 2024\n\nPermission is hereby granted...";
	vd.info_box("License Agreement", "License Text", license);
}
```
