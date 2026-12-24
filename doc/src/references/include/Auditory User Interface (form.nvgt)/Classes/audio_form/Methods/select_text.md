# select_text
Selects text in an input box.

`bool audio_form::select_text(int control_index, int sel_start = -1, int sel_end = -1);`

## Arguments:
* int control_index: the index of the input box.
* int sel_start = -1: the byte offset of the first character to select, starting from 0, or -1 to select nothing.
* int sel_end = -1: the byte offset of the last character to select, or -1 to select until the end of the text.

## Returns:
bool: true on success, false otherwise.

## Remarks:
The character at `sel_end` is part of the selection. The offsets refer to the text returned by `get_text_reference`.

The cursor doesn't move and nothing is spoken. What the user types next replaces the selection, so it's convenient to select a suggested value.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Rename");
	audio_form f;
	f.create_window("Rename", false);
	int name = f.create_input_box("&New name", "Untitled");
	int ok = f.create_button("&OK", true, true);
	f.select_text(name, 0); // Select everything, so that typing replaces the text.
	f.focus(name);
	while (!f.is_pressed(ok)) {
		wait(5);
		f.monitor();
	}
	alert("New name", f.get_text(name));
}
```
