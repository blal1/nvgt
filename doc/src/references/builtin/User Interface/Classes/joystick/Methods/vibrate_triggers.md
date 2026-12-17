# vibrate_triggers
Activates rumble motors in the controller's triggers.

`bool vibrate_triggers(uint16 left, uint16 right, int duration);`

## Arguments:
* uint16 left: intensity of the left trigger rumble, 0 to 65535.
* uint16 right: intensity of the right trigger rumble, 0 to 65535.
* int duration: how long to vibrate in milliseconds.

## Returns:
bool: true if trigger vibration was started successfully, false otherwise.

## Remarks:
Some controllers, particularly Xbox One and newer Xbox controllers, have rumble motors built into the triggers themselves. This allows for more precise haptic feedback, such as simulating the feeling of pulling a trigger or the tension of a bowstring.

Check the `can_vibrate_triggers` property to see if this feature is supported on the current controller.

## Example:
```NVGT
void main() {
	show_window("Trigger Rumble Test");
	joystick pad;
	if (!pad.active) return;
	if (!pad.can_vibrate_triggers) {
		screen_reader_output("This controller doesn't support trigger rumble.", true);
		return;
	}
	screen_reader_output("Pull the triggers to feel rumble.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		// Rumble proportional to how far triggers are pulled
		int left = pad.slider_1 / 2; // Scale to 0-32767
		int right = pad.slider_2 / 2;
		pad.vibrate_triggers(left, right, 50);
	}
}
```
