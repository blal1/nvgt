# button_pressed
Checks if a button was just pressed since the last check.

`bool button_pressed(int button);`

## Arguments:
* int button: the button index to check. Use constants from the `joystick_control_type` enum.

## Returns:
bool: true if the button was just pressed, false otherwise.

## Remarks:
This function returns true only once per button press, at the moment the button is first pushed down. Subsequent calls will return false until the button is released and pressed again. This makes it ideal for triggering one-shot actions like menu selection, jumping, or firing.

The pressed state is cleared after you read it, so calling this function multiple times for the same button in the same frame will return true only on the first call.

## Example:
```NVGT
void main() {
	show_window("Press Test");
	joystick pad;
	if (!pad.active) return;
	int count = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (pad.button_pressed(JOYSTICK_BUTTON_A)) {
			count++;
			screen_reader_output("Pressed " + count + " times", true);
		}
	}
}
```
