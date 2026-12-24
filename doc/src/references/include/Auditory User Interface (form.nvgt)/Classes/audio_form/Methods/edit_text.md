# edit_text
Overwrites part of the text of an input box or status bar.

`bool audio_form::edit_text(int control_index, string new_text, int position, int edit_mode = edit_mode_trim_to_length);`

## Arguments:
* int control_index: the index of the input box or status bar.
* string new_text: the text to write.
* int position: the byte offset at which to begin writing, starting from 0.
* int edit_mode = edit_mode_trim_to_length: what to do with the rest of the text (see `text_edit_mode_constants`).

## Returns:
bool: true if the control accepts text, false otherwise.

## Remarks:
With `edit_mode_replace`, everything from the position on is removed and the new text takes its place. With `edit_mode_trim_to_length`, the new text covers the old one character by character and whatever would go beyond the end of the old text is dropped. `edit_mode_append_to_end` does the same, but keeps the part that goes beyond the end.

The text stays the same if the position is at or beyond its end or if the result would be longer than the maximum length of the input box. This method still returns true in these cases. To add text at the end, use `add_text`.

## Example
```NVGT
#include "form.nvgt"

void main() {
	audio_form f;
	f.create_window();
	int box = f.create_input_box("Text", "Hello world");
	string results;
	f.edit_text(box, "XY", 6, edit_mode_replace);
	results += f.get_text(box) + "\n"; // Hello XY
	f.set_text(box, "Hello world");
	f.edit_text(box, "there my friend", 6, edit_mode_trim_to_length);
	results += f.get_text(box) + "\n"; // Hello there
	f.set_text(box, "Hello world");
	f.edit_text(box, "there my friend", 6, edit_mode_append_to_end);
	results += f.get_text(box); // Hello there my friend
	alert("Results", results);
}
```
