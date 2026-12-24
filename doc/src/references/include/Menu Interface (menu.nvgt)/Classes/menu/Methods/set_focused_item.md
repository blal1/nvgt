# set_focused_item
Moves the cursor to an item, with control over whether it's spoken.

`bool menu::set_focused_item(int index, bool speak_change);`

## Arguments:
* int index: the index of the item, starting from 0, or -1 for none.
* bool speak_change: should the item be spoken?

## Returns:
bool: true on success, false if the item doesn't exist.

## Remarks:
Assigning a value to the `focused_item` property does the same silently.

If `focus_first_item` is true, the intro moves the cursor back to the first item. To open a menu on another one, leave it set to false, as this example does.

## Example
```NVGT
#include "menu.nvgt"

void main() {
	show_window("Speed");
	int speed = 1; // The current setting.
	menu m;
	m.intro_text = "Game speed";
	m.add_items({"Slow", "Normal", "Fast"});
	m.set_focused_item(speed, false); // The intro will speak it.
	int choice = m.run();
	if (choice >= 0) speed = choice;
	alert("Speed", m.get_item_text(speed));
}
```
