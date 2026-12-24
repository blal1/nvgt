# button_released
Checks if a button was just released.

`bool button_released(int button);`

## Arguments:
* int button: the button index to check. Use constants from the `joystick_control_type` enum.

## Returns:
bool: true if the button went up during the last update, false otherwise.

## Remarks:
This method returns true once per button release. It is useful for actions that should happen when a button is let go, such as releasing a charged attack.

The released state is cleared after you read it and also by the next update of the gamepad, whether you have read it or not. Updates happen in `wait()` and `refresh_window()`, so check the buttons you are interested in after every call to these functions.

## Example:
```NVGT
void main() {
	show_window("Release Test");
	joystick pad;
	if (!pad.active) {
		alert("Error", "Please connect a gamepad and try again.");
		return;
	}
	timer charge;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (pad.button_pressed(JOYSTICK_BUTTON_A)) {
			charge.restart();
			screen_reader_output("Charging...", true);
		}
		if (pad.button_released(JOYSTICK_BUTTON_A))
			screen_reader_output("Released after " + charge.elapsed + " milliseconds!", true);
	}
}
```
