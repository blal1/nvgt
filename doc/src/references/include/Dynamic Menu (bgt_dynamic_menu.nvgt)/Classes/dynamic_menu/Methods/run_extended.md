# run_extended
Runs the menu, beginning at a certain item.

`int dynamic_menu::run_extended(string intro, bool is_intro_tts, int start_position, bool auto_speak_first);`

## Arguments:
* string intro: the text to speak or sound file to play first, or an empty string for nothing.
* bool is_intro_tts: true if the intro is text, false if it's a sound file.
* int start_position: the position of the item to start on, starting from 1, or 0 for none.
* bool auto_speak_first: should this item be spoken after the intro? This must be false if `start_position` is 0.

## Returns:
int: the position of the chosen item, starting from 1, 0 if the user pressed escape, or -1 if there was an error.

## Remarks:
In addition to the errors described for `run`, -1 is returned if `start_position` is higher than the number of items, or if `auto_speak_first` is true and `start_position` is 0.

## Example
```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Extended menu");
	int speed = 2;
	dynamic_menu m;
	m.add_item_tts("Slow");
	m.add_item_tts("Normal");
	m.add_item_tts("Fast");
	// Start on the current setting.
	int choice = m.run_extended("Game speed", true, speed, true);
	if (choice > 0) speed = choice;
	alert("Speed", "The game speed is now " + speed);
}
```
