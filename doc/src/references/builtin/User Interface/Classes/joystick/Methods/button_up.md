# button_up
Checks if a specific button on the gamepad is currently not pressed.

`bool button_up(int button);`

## Arguments:
* int button: the button index to check. Use constants from the `joystick_control_type` enum.

## Returns:
bool: true if the button is currently not pressed, false if it is held down.

## Remarks:
This is the logical opposite of `button_down`. It returns true when the button is in its resting (unpressed) state.

## Example:
```NVGT
void main() {
	show_window("Button Up Test");
	joystick pad;
	if (!pad.active) return;
	screen_reader_output("Hold A to pause the counter", true);
	int counter = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(100);
		if (pad.button_up(JOYSTICK_BUTTON_A)) {
			counter++;
			screen_reader_output(counter + "", false);
		}
	}
}
```
