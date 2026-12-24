# create_input_box
Creates an input box, also known as a text field, and adds it to the form.

`int audio_form::create_input_box(string caption, string default_text = "", string password_mask = "", int maximum_length = 0, bool read_only = false, bool multiline = false, bool multiline_enter = true);`

## Arguments:
* string caption: the label of the input box. An ampersand (`&`) before a letter or digit makes alt plus that character a shortcut that focuses the input box.
* string default_text = "": the text that the input box contains to begin with.
* string password_mask = "": the character to speak in place of those in the text, for example `"*"`. Only the first character of this string is used. Leave it empty for a normal input box.
* int maximum_length = 0: the maximum length of the text in bytes, or 0 for no limit. Characters outside of ASCII take more than one byte. A longer default text is shortened and the error `form_error_text_too_long` is set, but the control is still created.
* bool read_only = false: can the user only read the text and not change it?
* bool multiline = false: can the text have several lines?
* bool multiline_enter = true: in a multiline input box, should enter insert a new line? If this is false enter presses the primary button, and shift+enter or control+enter inserts a new line.

## Returns:
int: the control index of the new input box, or -1 if there was an error. To get error information, look at `audio_form::get_last_error();`.

## Remarks:
The user has the editing keys that are common in text fields:
* Left and right arrow: move by character. Control with left or right arrow: move by word.
* Up and down arrow: move by line. In a single line input box they go to the beginning or the end and read the whole text.
* Home and end: go to the beginning or end of the line. Control+home and control+end: go to the beginning or end of the text.
* Shift with these keys: select text.
* Control+a: select all. Control+c, control+x and control+v: copy, cut and paste.
* Backspace and delete: delete a character, or the selection. With control, a word.
* Control+g: open a dialog that goes to a given line and column. See `set_enable_go_to_index`.
* Control+f: open a search dialog in a multiline input box that isn't empty. F3 and shift+f3 repeat the search forwards and backwards. See `set_enable_search`.
* F2 and shift+f2: change the keyboard echo between characters, words, characters and words, and none.

Text can't be copied or cut from an input box that has a password mask, but the mask is only a matter of speech. `get_text` returns what was really typed.

When the maximum length is reached, further characters are ignored without any message.

Pasting several lines of text into a single line input box only inserts the first line.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Input boxes");
	audio_form f;
	f.create_window("Create an account", false);
	int rules = f.create_input_box("&Rules", "Be nice.\nDon't cheat.", "", 0, true, true); // Read only, multiline.
	int name = f.create_input_box("&User name", "", "", 20); // At most 20 bytes.
	int password = f.create_input_box("&Password", "", "*");
	int about = f.create_input_box("&About you", "", "", 0, false, true); // Enter inserts new lines here.
	int ok = f.create_button("&OK", true);
	int cancel = f.create_button("Cancel", false, true);
	f.focus(name);
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(cancel)) break;
		if (f.is_pressed(ok)) {
			if (f.get_text(name).empty()) {
				speak("Please enter a user name.");
				f.focus(name);
				continue;
			}
			alert("Account", f.get_text(name) + " chose a password of " + f.get_text(password).length() + " characters");
			break;
		}
	}
}
```
