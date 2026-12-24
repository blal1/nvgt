# create_tab_panel
Creates a tab panel, a horizontal list of page names, and adds it to the form.

`int audio_form::create_tab_panel(string caption, int maximum_items = 0, bool repeat_boundary_items = false);`

## Arguments:
* string caption: the label of the tab panel. An ampersand (`&`) before a letter or digit makes alt plus that character a shortcut that focuses the panel.
* int maximum_items = 0: the maximum number of tabs, or 0 for no limit.
* bool repeat_boundary_items = false: should the first or last tab be spoken again if the user tries to move beyond it?

## Returns:
int: the control index of the new tab panel, or -1 if there was an error. To get error information, look at `audio_form::get_last_error();`.

## Remarks:
A tab panel is a list (its type is `ct_list` and all the list methods work with it) with a few differences. The user moves with the left and right arrow keys instead of up and down, the word tab is spoken after each item, and items can't be checked.

A tab panel doesn't show or hide anything by itself. Watch its position with `get_list_position` and change the rest of the form to match, either by hiding controls with `set_state` as in this example or by exchanging a subform with `set_subform`.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Tab panels");
	audio_form f;
	f.create_window("Settings", false);
	int pages = f.create_tab_panel("&Pages");
	f.add_list_item(pages, "Sound");
	f.add_list_item(pages, "Game");
	int volume = f.create_slider("&Volume", 50); // Belongs to the sound page.
	int hints = f.create_checkbox("Speak &hints", true); // Belongs to the game page.
	int close = f.create_button("Close", true, true);
	int page = -1;
	f.focus(pages);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
		if (f.get_list_position(pages) == page) continue;
		page = f.get_list_position(pages);
		f.set_state(volume, true, page == 0);
		f.set_state(hints, true, page == 1);
	}
}
```
