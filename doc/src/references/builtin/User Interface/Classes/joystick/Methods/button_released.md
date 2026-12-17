# button_released
Checks if a button was just released since the last check.

`bool button_released(int button);`

## Arguments:
* int button: the button index to check. Use constants from the `joystick_control_type` enum.

## Returns:
bool: true if the button was just released, false otherwise.

## Remarks:
This function returns true only once per button release, at the moment the button is let go. Like `button_pressed`, the released state is cleared after you read it.

This can be useful for actions that should trigger when a button is released rather than pressed, such as releasing a charged attack or confirming a held action.

## Example:
```NVGT
void main() {
	show_window("Release Test");
	joystick pad;
	if (!pad.active) return;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (pad.button_pressed(JOYSTICK_BUTTON_A))
			screen_reader_output("Charging...", true);
		if (pad.button_released(JOYSTICK_BUTTON_A))
			screen_reader_output("Released!", true);
	}
}
```
