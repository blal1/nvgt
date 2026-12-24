# buttons_released
Returns an array of all buttons that were just released.

`int[]@ buttons_released();`

## Returns:
int[]@: an array containing the indices of all buttons that went up during the last update.

## Remarks:
Reading this clears the released state for all returned buttons, just like calling `button_released` for each one. The state is also cleared by the next update of the gamepad, which happens in `wait()` and `refresh_window()`.

## Example:
```NVGT
void main() {
	show_window("Buttons Released");
	joystick pad;
	if (!pad.active) return;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int[]@ released = pad.buttons_released();
		for (uint i = 0; i < released.length(); i++)
			screen_reader_output("Button " + released[i] + " released", true);
	}
}
```
