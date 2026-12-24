# create_button
Creates a new button and adds it to the form.

`int audio_form::create_button(string caption, bool primary = false, bool cancel = false, bool overwrite = true);`

## Arguments:
* string caption: the label of the button. An ampersand (`&`) before a letter or digit makes alt plus that character a shortcut that focuses the button.
* bool primary = false: should this button be pressed when the user presses enter on a list or an input box?
* bool cancel = false: should this button be pressed when the user presses escape anywhere on the form?
* bool overwrite = true: if another button is already the primary or cancel button, should this one take its place?

## Returns:
int: the control index of the new button, or -1 if there was an error. To get error information, look at `audio_form::get_last_error();`.

## Remarks:
Space and enter press the focused button. Your program finds out by calling `is_pressed` in its loop.

There is at most one primary button and one cancel button on a form, and one button can be both. If `overwrite` is false and another button already has a role, the new button is still created but doesn't get that role. The primary button isn't pressed by enter if the focus is on another button (which is pressed instead), in a multiline input box where enter inserts a new line, or on a checkbox, slider, link, progress bar, status bar, keyboard area or subform.

A form without a cancel button does nothing when escape is pressed. In that case you can check `key_pressed(KEY_ESCAPE)` in your loop.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Buttons");
	audio_form f;
	f.create_window("Delete a file", false);
	int filename = f.create_input_box("&File to delete", "example.txt");
	int remove = f.create_button("&Delete", true); // Enter in the input box presses this.
	int help = f.create_button("&Help");
	int cancel = f.create_button("Cancel", false, true); // Escape presses this.
	f.focus(filename);
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(help)) speak("Type the name of a file, then press enter.");
		if (f.is_pressed(remove)) {
			alert("Result", "You chose to delete " + f.get_text(filename));
			break;
		}
		if (f.is_pressed(cancel)) break;
	}
}
```
