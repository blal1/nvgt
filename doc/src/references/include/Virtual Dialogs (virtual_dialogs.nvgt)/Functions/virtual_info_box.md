# virtual_info_box
Displays a text that the user can read line by line.

`bool virtual_info_box(const string title, const string label, const string text);`

## Arguments:
* const string title: the title of the dialog.
* const string label: the caption of the text.
* const string text: the text itself, which can have several lines.

## Returns:
bool: true if the user closed the dialog with enter or the close button, false if they pressed escape.

## Remarks:
Prefer this to `virtual_alert` for anything longer than a sentence or two, since the user can move through the text with the arrow keys and copy it.

## Example
```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	show_window("Help");
	string text = "Arrow keys: move\nSpace: jump\nEscape: pause";
	virtual_info_box("Help", "Keys", text);
}
```
