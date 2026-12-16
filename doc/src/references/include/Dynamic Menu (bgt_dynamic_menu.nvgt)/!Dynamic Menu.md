# Dynamic Menu
This include provides a fully dynamic and extendable menu system originally from BGT. It supports both audio files and text-to-speech for menu items, joystick input, callbacks, and various navigation options.

`#include "bgt_dynamic_menu.nvgt"`

## Example

```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Menu Example");
	
	dynamic_menu menu;
	menu.wrap = true;
	menu.allow_escape = true;
	
	// Add items using TTS
	menu.add_item_tts("Start Game", "start");
	menu.add_item_tts("Options", "options");
	menu.add_item_tts("Exit", "exit");
	
	int result = menu.run("Main Menu", true);
	
	if (result == 0) {
		// Escape pressed
	} else {
		string item_name = menu.get_item_name(result);
		if (item_name == "exit") {
			exit();
		}
	}
}
```

## Features
* Audio file or TTS-based menu items
* Keyboard and joystick navigation
* Wrapping and home/end key support
* User callback functions for custom behavior
* Screen reader output support

## Remarks
The menu uses 1-based indexing for items. A return value of 0 indicates the user pressed Escape (if `allow_escape` is true), and -1 indicates an error.

You can mix audio and TTS items in the same menu. Audio items are added with `add_item()`, and TTS items with `add_item_tts()`.
