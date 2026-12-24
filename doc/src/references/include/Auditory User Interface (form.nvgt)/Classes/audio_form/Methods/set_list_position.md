# set_list_position
Moves the cursor of a list to an item.

`bool audio_form::set_list_position(int control_index, int position = -1, bool speak_new_item = false);`

## Arguments:
* int control_index: the index of the list.
* int position = -1: the index of the item, starting from 0, or -1 to take the cursor off the list.
* bool speak_new_item = false: should the item be spoken?

## Returns:
bool: true if the cursor was successfully moved, false otherwise.

## Remarks:
The event callback isn't called.

Use this before `focus` to make the user start on the item that corresponds to a current setting.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Language");
	string[] languages = {"English", "French", "German"};
	int current = 1; // Perhaps read from a configuration file.
	audio_form f;
	f.create_window("Settings", false);
	int language = f.create_list("&Language");
	for (uint i = 0; i < languages.length(); i++) f.add_list_item(language, languages[i]);
	f.set_list_position(language, current);
	int ok = f.create_button("&OK", true, true);
	f.focus(language); // French is spoken.
	while (!f.is_pressed(ok)) {
		wait(5);
		f.monitor();
	}
	alert("Language", languages[f.get_list_position(language)]);
}
```
