# menu
This class gives you an easy way to create a typical game menu, with optional sounds, wrapping, item IDs and searching. It's built on the list control of `audio_form`.

`#include "menu.nvgt"`

`menu();`

## Remarks:
Create a menu, set the properties you want, add the items, then either:
* call `run`, which waits until the user has chosen an item or left the menu, or
* call `monitor` in a loop of your own, if something else must happen while the menu is open.

Items are numbered from 0. When the menu closes, `selected_item` is the index of the chosen item and `selected_item_id` its ID, if you gave it one. If the user pressed escape, `selected_item` is -1.

Key presses only reach the menu while your program has a game window, so call `show_window` first.

The keys available to the user are:
* Up and down arrow, home and end: move through the items.
* Letters and digits: go to the next item beginning with what was typed (see `first_letter_navigation`).
* Enter: choose the item. Escape: leave the menu (see `allow_escape`).
* Control+g: go to an item by number. Control+f: search for an item. F3 and shift+f3: repeat the search. See `allow_go_to_index` and `allow_search`.

By default no item is focused when a menu opens, so that the user hears the intro and then presses an arrow key to begin. Until then up arrow and enter do nothing, while down arrow, home and end work. Set `focus_first_item` to true, before adding the items, if you prefer to start on the first one.

A menu keeps its items and its position after it closes, so you can run the same object again. The intro isn't spoken again unless you set `automatic_intro` to true.

Those who come from BGT may be looking for `dynamic_menu`, which is available in bgt_dynamic_menu.nvgt. For new games this class is the better choice: it speaks through the user's screen reader without configuration and has more features. Mind that its items are numbered from 0 instead of 1, and that escape gives -1 instead of 0.

## Example
```NVGT
#include "menu.nvgt"

void main() {
	show_window("My game");
	menu m;
	m.intro_text = "Main menu. Use the arrow keys to choose, then press enter.";
	m.wrap = true;
	m.focus_first_item = true;
	m.add_item("New game", "new");
	m.add_item("Options", "options");
	m.add_item("Exit", "exit");
	while (true) {
		m.run();
		if (m.selected_item < 0 or m.selected_item_id == "exit") break; // Escape or exit.
		if (m.selected_item_id == "new") alert("New game", "The game would start here.");
		if (m.selected_item_id == "options") alert("Options", "There are none yet.");
		m.automatic_intro = true; // Speak the intro when the menu is run again.
	}
}
```

This example runs the menu without blocking, which lets the program do something else at the same time:

```NVGT
#include "menu.nvgt"

void main() {
	show_window("My game");
	menu m;
	m.intro_text = "Choose quickly, you have 10 seconds.";
	m.add_item("Fight");
	m.add_item("Flee");
	timer t;
	while (m.monitor()) {
		wait(5);
		if (t.elapsed < 10000) continue;
		alert("Too late", "You didn't choose in time.");
		return;
	}
	if (m.selected_item >= 0) alert("Selected", m.get_item_text(m.selected_item));
}
```
