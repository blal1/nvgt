# set_item_text
Changes the text of an item.

`bool menu::set_item_text(int index, const string&in new_text);`

## Arguments:
* int index: the index of the item, starting from 0.
* const string&in new_text: the new text.

## Returns:
bool: true on success, false if the item doesn't exist.

## Remarks:
Nothing is spoken. This is convenient for options that show their current value.

## Example
```NVGT
#include "menu.nvgt"

void main() {
	show_window("Options");
	bool music = true;
	menu m;
	m.intro_text = "Options";
	m.focus_first_item = true;
	m.add_item("Music: on", "music");
	m.add_item("Go back");
	while (m.run() == 0) {
		music = !music;
		m.set_item_text(0, "Music: " + (music ? "on" : "off"));
		speak(m.get_item_text(0));
	}
}
```
