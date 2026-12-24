# button_pressed
Checks if a button was just pressed.

`bool button_pressed(int button);`

## Arguments:
* int button: the button index to check. Use constants from the `joystick_control_type` enum.

## Returns:
bool: true if the button went down during the last update, false otherwise.

## Remarks:
This method returns true once per button press. This makes it ideal for one-shot actions like choosing a menu item, jumping, or firing. For actions that continue while the button is held, use `button_down`.

The pressed state is cleared after you read it, so calling this method again for the same button returns false.

It is also cleared by the next update of the gamepad, whether you have read it or not. Updates happen in `wait()` and `refresh_window()`, so check the buttons you are interested in after every call to these functions.

## Example:
```NVGT
void main() {
	show_window("Press Test");
	joystick pad;
	if (!pad.active) {
		alert("Error", "Please connect a gamepad and try again.");
		return;
	}
	int count = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (pad.button_pressed(JOYSTICK_BUTTON_A)) {
			count++;
			screen_reader_output("Pressed " + count + (count == 1 ? " time" : " times"), true);
		}
	}
}
```
