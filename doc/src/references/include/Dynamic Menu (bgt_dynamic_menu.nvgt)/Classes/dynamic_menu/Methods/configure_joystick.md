# configure_joystick
Lets the user control the menu with a joystick or gamepad as well as with the keyboard.

`bool dynamic_menu::configure_joystick(joystick@ new_stick = null, int ok_button = -1, int cancel_button = -1);`

## Arguments:
* joystick@ new_stick = null: the joystick to use, or null for none.
* int ok_button = -1: the number of the button that chooses an item, or -1 for none.
* int cancel_button = -1: the number of the button that leaves the menu, or -1 for none. It only works if `allow_escape` is true.

## Returns:
bool: true on success, false if both buttons are the same.

## Remarks:
The user moves through the menu by pushing the stick up or down. It must return to the middle before it can be used to move again.

Only pass a joystick that is connected. One that isn't active reports its position as fully up, so the menu jumps to the last item as soon as it opens.

## Example
```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Joystick menu");
	dynamic_menu m;
	joystick stick;
	if (stick.active) m.configure_joystick(stick, JOYSTICK_BUTTON_A, JOYSTICK_BUTTON_B);
	m.add_item_tts("Play");
	m.add_item_tts("Exit");
	m.run("Main menu", true);
}
```
