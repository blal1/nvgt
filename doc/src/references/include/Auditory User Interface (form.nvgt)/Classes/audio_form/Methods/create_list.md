# create_list
Creates a new list control and adds it to the audio form.

`int audio_form::create_list(string caption, int maximum_items = 0, bool multiselect = false, bool repeat_boundary_items = false);`

## Arguments:
* string caption: the label to attach to this list.
* int maximum_items = 0: the maximum number of allowed items, 0 for unlimited.
* bool multiselect = false: can the user select multiple items in this list?
* bool repeat_boundary_items = false: do items repeat if you press the arrow keys at the edge of the list?

## Returns:
int: the control index of the new list, or -1 if there was an error. To get error information, look at `audio_form::get_last_error();`.

## Example
```nvgt
#include "form.nvgt"

void main() {
	audio_form f;
	f.create_window("Select Level");
	int level_list = f.create_list("Available Levels:", 0, false, true);
	f.add_list_item(level_list, "Tutorial");
	f.add_list_item(level_list, "Forest");
	f.add_list_item(level_list, "Castle");
	f.add_list_item(level_list, "Final Boss");
	int play_btn = f.create_button("Play", true);

	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(play_btn)) {
			int pos = f.get_list_position(level_list);
			string level = f.get_list_item(level_list, pos);
			alert("Selected", "Playing: " + level);
			break;
		}
	}
}
```
