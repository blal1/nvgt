# buttons_down
Returns an array of all buttons currently held down.

`int[]@ buttons_down();`

## Returns:
int[]@: an array containing the indices of all buttons that are currently pressed.

## Remarks:
This method returns every button that is currently in the pressed state. The array contains button indices that can be compared against the `joystick_control_type` enum constants.

## Example:
```NVGT
void main() {
	show_window("Buttons Down");
	joystick pad;
	if (!pad.active) return;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(100);
		int[]@ held = pad.buttons_down();
		if (held.length() > 0)
			screen_reader_output(held.length() + " button(s) held", false);
	}
}
```
