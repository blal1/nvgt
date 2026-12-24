# create_status_bar
Creates a status bar, a control that only shows a short text, and adds it to the form.

`int audio_form::create_status_bar(string caption, string text);`

## Arguments:
* string caption: the label of the status bar. An ampersand (`&`) before a letter or digit makes alt plus that character a shortcut that focuses it.
* string text: the initial text.

## Returns:
int: the control index of the new status bar, or -1 if there was an error. To get error information, see `audio_form::get_last_error();`.

## Remarks:
The text is spoken when the user moves to the status bar. Change it with `set_text`, `add_text` or `edit_text` and read it with `get_text`. A change isn't announced, so call `speak` as well if the user should hear about it at once.

The user can't move through the text of a status bar by character or word. For longer texts, use a read only input box.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Status bars");
	audio_form f;
	f.create_window("Dice", false);
	int roll = f.create_button("&Roll", true);
	int status = f.create_status_bar("&Status", "No rolls yet");
	int close = f.create_button("Close", false, true);
	f.focus(roll);
	int rolls = 0;
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
		if (!f.is_pressed(roll)) continue;
		rolls++;
		int result = random(1, 6);
		f.set_text(status, "Rolled " + rolls + " times, last result " + result);
		speak("" + result);
	}
}
```
