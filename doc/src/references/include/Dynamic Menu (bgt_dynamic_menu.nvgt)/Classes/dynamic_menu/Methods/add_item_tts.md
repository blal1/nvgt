# add_item_tts
Adds a text-to-speech menu item.

`int dynamic_menu::add_item_tts(string text, string name = "");`

## Arguments:
* string text: the text to speak for this item.
* string name = "": optional identifier for this item.

## Returns:
int: the 1-based position of the new item, or -1 if the menu is running.

## Remarks:
Cannot be called while the menu is running. The text is spoken using either SAPI or a screen reader, depending on the `speech_output` setting.

## Example:

```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("TTS Menu");
	
	dynamic_menu m;
	m.add_item_tts("New Game", "new");
	m.add_item_tts("Continue", "continue");
	m.add_item_tts("Settings", "settings");
	m.add_item_tts("Quit", "quit");
	
	int result = m.run("Welcome! Choose an option.", true);
}
```
