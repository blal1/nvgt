# buttons_pressed
Returns an array of all buttons that were just pressed.

`int[]@ buttons_pressed();`

## Returns:
int[]@: an array containing the indices of all buttons that were just pressed since the last check.

## Remarks:
This method returns all buttons that transitioned from unpressed to pressed since the last time you checked. Reading this clears the pressed state for all returned buttons, similar to calling `button_pressed` for each one.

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
