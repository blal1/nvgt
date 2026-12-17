# joystick
The joystick class allows your game to receive input from gamepads and joysticks connected to the user's system.

`joystick();`

## Remarks:
When you create a joystick object, NVGT automatically attempts to open the user's preferred gamepad if one is available. If you want to let the user choose a specific controller, use the `list_joysticks` method to get a list of names and then `set` to select one by index.

NVGT's joystick class is built on SDL's gamepad API, which uses a standard controller layout (similar to an Xbox controller). This means that button indices are consistent across different controller brands. Use the `joystick_control_type` enum constants like `JOYSTICK_BUTTON_A`, `JOYSTICK_BUTTON_B`, etc., to check specific buttons.

Axis values in NVGT range from 0 to 65535 (centered at 32768), unlike BGT which used -1000 to 1000. This provides higher precision for analog controls. For analog sticks, forward/up movement decreases the value below 32768, while backward/down movement increases it above 32768.

NVGT also adds modern gamepad features not available in BGT, including:
* Controller vibration (rumble) via the `vibrate` and `vibrate_triggers` methods
* LED color control on supported controllers via `set_led`
* Battery status via the `power_info` property
* Controller type detection via the `type` property

The joystick object automatically updates its state when you call `wait()` or similar functions. For best results, check button states once per frame in your game loop.

## Example:
```NVGT
void main() {
	show_window("Gamepad Demo");
	joystick pad;
	if (!pad.active) {
		alert("Error", "No gamepad detected. Please connect a controller and try again.");
		return;
	}
	screen_reader_output("Gamepad connected: " + pad.name, true);
	screen_reader_output("Press A to beep, B to exit, or use the left stick.", true);

	int last_x = 32768;
	while (true) {
		wait(5);
		// Check for exit
		if (key_pressed(KEY_ESCAPE) || pad.button_pressed(JOYSTICK_BUTTON_B))
			break;

		// A button makes a beep
		if (pad.button_pressed(JOYSTICK_BUTTON_A)) {
			// Vibrate the controller briefly as feedback
			pad.vibrate(30000, 30000, 100);
			screen_reader_output("Beep!", true);
		}

		// Announce stick position changes
		int x = pad.x;
		if (x < 16384 && last_x >= 16384)
			screen_reader_output("Left", true);
		else if (x > 49152 && last_x <= 49152)
			screen_reader_output("Right", true);
		else if (x >= 16384 && x <= 49152 && (last_x < 16384 || last_x > 49152))
			screen_reader_output("Center", true);
		last_x = x;
	}
}
```
