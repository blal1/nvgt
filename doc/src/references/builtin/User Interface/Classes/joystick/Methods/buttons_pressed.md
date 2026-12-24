# buttons_pressed
Returns an array of all buttons that were just pressed.

`int[]@ buttons_pressed();`

## Returns:
int[]@: an array containing the indices of all buttons that went down during the last update.

## Remarks:
Reading this clears the pressed state for all returned buttons, just like calling `button_pressed` for each one. The state is also cleared by the next update of the gamepad, which happens in `wait()` and `refresh_window()`, so call this method after every call to these functions if you don't want to miss anything.

This is useful for screens where the user chooses a button for an action.

## Example:
```NVGT
void main() {
	show_window("Buttons Pressed");
	joystick pad;
	if (!pad.active) return;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int[]@ pressed = pad.buttons_pressed();
		for (uint i = 0; i < pressed.length(); i++)
			screen_reader_output("Button " + pressed[i] + " pressed", true);
	}
}
```
