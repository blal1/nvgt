# buttons_up
Returns an array of all buttons that are currently not pressed.

`int[]@ buttons_up();`

## Returns:
int[]@: an array containing the indices of all buttons that are in the unpressed state.

## Remarks:
This is the complement of `buttons_down`. It returns the indices of all buttons that are not currently being held, including those of the standard layout that the controller doesn't actually have, such as paddles. The array is empty if no gamepad is open.

## Example:
```NVGT
void main() {
	show_window("Buttons Up");
	joystick pad;
	if (!pad.active) return;
	int[]@ up_buttons = pad.buttons_up();
	screen_reader_output(up_buttons.length() + " buttons are not pressed", true);
}
```
