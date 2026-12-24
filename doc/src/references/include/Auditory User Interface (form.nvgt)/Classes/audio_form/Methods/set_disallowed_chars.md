# set_disallowed_chars
Restricts the characters that the user can type or paste into an input box.

`bool audio_form::set_disallowed_chars(int control_index, string chars, bool use_only_disallowed_chars = false, string char_disallowed_description = "");`

## Arguments:
* int control_index: the index of the input box.
* string chars: the characters concerned. Pass an empty string to remove all those that were set before.
* bool use_only_disallowed_chars = false: if this is false, the characters are forbidden. If it's true, they are the only ones that are allowed.
* string char_disallowed_description = "": what to speak when the user types or pastes something that isn't allowed, or an empty string for silence.

## Returns:
bool: true if the characters were successfully set, false otherwise.

## Remarks:
Characters are added to those of earlier calls on the same control. To replace them, first call this method with an empty string.

Upper and lower case letters are different, so list both if necessary. In a multiline input box, a list of allowed characters must include `"\n"` if the user should be able to insert lines.

The text that you set yourself with `set_text` isn't checked. See `is_disallowed_char` for that.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Restricted text");
	audio_form f;
	f.create_window("Score", false);
	int score = f.create_input_box("&Points", "", "", 6);
	f.set_disallowed_chars(score, "0123456789", true, "Only digits");
	int filename = f.create_input_box("&File name");
	f.set_disallowed_chars(filename, "\\/:*?\"<>|", false, "Not allowed in file names");
	int ok = f.create_button("&OK", true, true);
	f.focus(score);
	while (!f.is_pressed(ok)) {
		wait(5);
		f.monitor();
	}
	alert("Points", "" + parse_int(f.get_text(score)));
}
```
