# create_checkbox
Creates a new checkbox and adds it to the form.

`int audio_form::create_checkbox(string caption, bool initial_value = false, bool read_only = false);`

## Arguments:
* string caption: the label of the checkbox. An ampersand (`&`) before a letter or digit makes alt plus that character a shortcut that focuses the checkbox.
* bool initial_value = false: the initial state of the checkbox (true = checked, false = unchecked).
* bool read_only = false: if this is true, the user can't change the state.

## Returns:
int: the control index of the new checkbox, or -1 if there was an error. To get error information, see `audio_form::get_last_error();`.

## Remarks:
The user toggles the checkbox with space. Read the state with `is_checked` and change it with `set_checkbox_mark`, which also works on read only checkboxes.

There is no separate notification that a checkbox has changed. You can compare `is_checked` with the previous value in your loop as the example does, or use `set_event_callback`.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Checkboxes");
	audio_form f;
	f.create_window("Sound settings", false);
	int music = f.create_checkbox("Play &music", true);
	int registered = f.create_checkbox("Registered version", true, true); // Read only.
	int close = f.create_button("Close", true, true);
	f.focus(music);
	bool was_checked = f.is_checked(music);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
		if (f.is_checked(music) != was_checked) {
			was_checked = f.is_checked(music);
			speak(was_checked ? "The music starts" : "The music stops", false);
		}
	}
}
```
