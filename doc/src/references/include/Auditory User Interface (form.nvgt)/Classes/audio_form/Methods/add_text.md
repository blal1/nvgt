# add_text
Inserts text into an input box or status bar without removing what is there.

`bool audio_form::add_text(int control_index, string new_text, int position = -1);`

## Arguments:
* int control_index: the index of the input box or status bar.
* string new_text: the text to insert.
* int position = -1: the byte offset at which to insert it, starting from 0, or -1 to add it at the end.

## Returns:
bool: true if the control accepts text, false otherwise. If the position is beyond the end of the text, the error is `form_error_invalid_index`.

## Remarks:
Nothing is spoken, and the user's cursor doesn't move. This makes it a good way to append messages to a log that the user may be reading.

If the result would be longer than the maximum length of the input box the text is left as it was, but this method still returns true.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Log");
	audio_form f;
	f.create_window("Log", false);
	int log = f.create_input_box("&Messages", "Started", "", 0, true, true);
	int add = f.create_button("&Add a message", true);
	int close = f.create_button("Close", false, true);
	f.focus(log);
	int count = 0;
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
		if (f.is_pressed(add)) {
			count++;
			f.add_text(log, "\nMessage " + count);
		}
	}
}
```
