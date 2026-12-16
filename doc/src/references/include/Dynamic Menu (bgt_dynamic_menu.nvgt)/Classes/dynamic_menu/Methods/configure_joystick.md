# configure_joystick
Configures joystick support for the menu.

`bool dynamic_menu::configure_joystick(joystick@ new_stick = null, int ok_button = -1, int cancel_button = -1);`

## Arguments:
* joystick@ new_stick = null: joystick object to use, or null to disable.
* int ok_button = -1: button index for selection (-1 to disable).
* int cancel_button = -1: button index for cancel (-1 to disable).

## Returns:
bool: true on success, false if ok_button equals cancel_button.

## Example:

```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Joystick Menu");
	
	joystick@ js = joystick(0);
	
	dynamic_menu m;
	if (@js != null) {
		m.configure_joystick(js, 0, 1); // Button 0 = OK, Button 1 = Cancel
	}
	
	m.add_item_tts("Play");
	m.add_item_tts("Exit");
	m.run("Menu", true);
}
```
