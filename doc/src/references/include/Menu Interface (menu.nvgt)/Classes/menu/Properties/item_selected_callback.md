# item_selected_callback
A function that is called when the user moves to another item, just before it's spoken, or null.

`menu_item_selected_callback@ menu::item_selected_callback;`

## Remarks:
The function has the signature `void function(menu@ m, int index)`, where `index` is the item that the user has moved to. It can't prevent the movement.

Despite its name, this isn't called when the user chooses an item with enter. It isn't called either when the cursor is moved by the intro or by your program, or with the search and go to commands.

A typical use is to give a preview of the item, such as changing to the voice whose name is about to be spoken.

## Example
```NVGT
#include "menu.nvgt"

int[] rates = {-5, 0, 5};

void preview(menu@ m, int index) {
	tts.rate = rates[index]; // The item will be heard at the rate that it stands for.
}

void main() {
	show_window("Speech rate");
	use_sr = false; // Speak with the tts voice, even if there is a screen reader.
	menu m;
	m.intro_text = "Choose a rate";
	@m.item_selected_callback = preview;
	m.add_items({"Slow", "Normal", "Fast"});
	m.run();
}
```
