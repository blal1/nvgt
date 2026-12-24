# create_list
Creates a list and adds it to the form.

`int audio_form::create_list(string caption, int maximum_items = 0, bool multiselect = false, bool repeat_boundary_items = false);`

## Arguments:
* string caption: the label of the list. An ampersand (`&`) before a letter or digit makes alt plus that character a shortcut that focuses the list.
* int maximum_items = 0: the maximum number of items, or 0 for no limit.
* bool multiselect = false: can the user check several items?
* bool repeat_boundary_items = false: should the first or last item be spoken again if the user tries to move beyond it? This also causes boundary events to be sent to the list's event callback.

## Returns:
int: the control index of the new list, or -1 if there was an error. To get error information, look at `audio_form::get_last_error();`.

## Remarks:
The list is empty at first. Fill it with `add_list_item`. Items are numbered from 0.

The keys available to the user are:
* Up and down arrow, home and end: move the cursor.
* Letters, digits, dash and underscore: go to the next item beginning with what was typed. Characters typed within a second of each other are combined. See `set_list_multinavigation`.
* Space: check or uncheck the item, if the list is a multiselect one. Control+a checks everything.
* Control+g: go to an item by number. Control+f: search for an item containing a text. F3 and shift+f3: repeat the search. See `set_enable_go_to_index` and `set_enable_search`.
* Enter: press the primary button of the form.

Use `get_list_position` to know where the cursor is, and `get_checked_list_items` to know what is checked in a multiselect list.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Lists");
	audio_form f;
	f.create_window("New game", false);
	int level = f.create_list("&Level");
	f.add_list_item(level, "Tutorial", "tut"); // The second string is an ID that the user never hears.
	f.add_list_item(level, "Forest", "forest");
	f.add_list_item(level, "Castle", "castle");
	int extras = f.create_list("&Equipment", 0, true); // Several items can be checked with space.
	f.add_list_item(extras, "Torch", -1, true); // Checked from the start.
	f.add_list_item(extras, "Rope");
	f.add_list_item(extras, "Map");
	int play = f.create_button("&Play", true);
	int cancel = f.create_button("Cancel", false, true);
	f.focus(level);
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(cancel)) return;
		if (f.is_pressed(play)) break;
	}
	string id = f.get_list_item_id(level, f.get_list_position(level));
	string text = "Level ID: " + id;
	int[]@ checked = f.get_checked_list_items(extras);
	for (uint i = 0; i < checked.length(); i++) text += "\nCarrying: " + f.get_list_item(extras, checked[i]);
	alert("New game", text);
}
```
