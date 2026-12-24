# dynamic_menu
A menu whose items are sound files or spoken texts.

`dynamic_menu();`

## Remarks:
Add the items with `add_item` and `add_item_tts`, then call `run`, which waits for the user to choose and returns the number of the item.

The keys available to the user are:
* Up and down arrow: move to the previous or next item.
* Home and end: go to the first or last item, if `enable_home_and_end` is true.
* Enter: choose the item. The enter key of the numeric keypad doesn't work.
* Escape: leave the menu, if `allow_escape` is true.

No item is focused when the menu opens, unless you use `run_extended`. The first press of down arrow goes to the first item and that of up arrow to the last. The user can move while the intro is still being spoken, which silences it.

By default text is spoken with a `tts_voice` object. Call `set_speech_mode` to use the screen reader.

You can keep the object and run it several times. For another menu with the same settings, call `reset(false)` and add new items.

## Example
```NVGT
#include "bgt_dynamic_menu.nvgt"

dynamic_menu m; // Shared by all the menus of the game.

int difficulty_menu() {
	m.reset(false);
	m.add_item_tts("Easy");
	m.add_item_tts("Hard");
	return m.run("Difficulty", true);
}

void main() {
	show_window("Simple menu");
	m.enable_home_and_end = true;
	int difficulty = difficulty_menu();
	if (difficulty > 0) alert("Selected", difficulty == 1 ? "You chose easy" : "You chose hard");
}
```
