# virtual_info_box
Displays a read-only text box with content.

`bool virtual_info_box(const string title, const string label, const string text);`

## Arguments:
* const string title: the title of the dialog window.
* const string label: the label for the text area.
* const string text: the content to display in the text area.

## Returns:
bool: true if the Close button was pressed, false if canceled.

## Example:

```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	string help_text = "Controls:\n\nArrow keys: Move\nSpace: Jump\nEscape: Pause";
	virtual_info_box("Help", "Game Controls", help_text);
}
```
