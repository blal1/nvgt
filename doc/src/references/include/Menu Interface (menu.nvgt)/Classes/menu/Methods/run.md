# run
Runs the menu until the user chooses an item or leaves.

`int menu::run();`

## Returns:
int: the index of the chosen item, starting from 0, or -1 if the user pressed escape.

## Remarks:
Nothing else in your program happens during this time, except for the callbacks of the menu. The return value is the same as the `selected_item` property.

If you run another menu or form right after this one, call `wait(5)` in between. The key that closed the first menu counts as pressed until the next `wait`, so otherwise it can choose the first item of the second menu, or close it, at once.

## Example
```NVGT
#include "menu.nvgt"

void main() {
	show_window("Two menus");
	menu m;
	m.intro_text = "Choose a character.";
	m.focus_first_item = true;
	m.add_items({"Knight", "Wizard"});
	int character = m.run();
	if (character < 0) return;
	wait(5); // Forget the enter key.
	menu m2;
	m2.intro_text = "Choose a difficulty.";
	m2.focus_first_item = true;
	m2.add_items({"Easy", "Hard"});
	int difficulty = m2.run();
	if (difficulty < 0) return;
	alert("Result", m.get_item_text(character) + ", " + m2.get_item_text(difficulty));
}
```
