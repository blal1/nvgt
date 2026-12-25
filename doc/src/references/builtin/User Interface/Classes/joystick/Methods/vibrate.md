# vibrate
Activates the controller's rumble motors.

`bool vibrate(uint16 low_frequency, uint16 high_frequency, int duration);`

## Arguments:
* uint16 low_frequency: intensity of the low-frequency (heavy) motor, 0 to 65535.
* uint16 high_frequency: intensity of the high-frequency (light) motor, 0 to 65535.
* int duration: how long to vibrate in milliseconds.

## Returns:
bool: true if vibration was started successfully, false if the controller doesn't support it or no controller is open.

## Remarks:
Most modern controllers have two rumble motors: a heavy one that creates deep, powerful vibrations, and a lighter one for subtle feedback. By adjusting the intensity of each motor independently, you can create a wide variety of haptic effects.

This method returns at once, while the controller continues to vibrate. Each call replaces the previous vibration. Pass 0 for both frequencies to stop any ongoing vibration.

Vibration needs your game to call `wait()` regularly, or it might not stop at the right time.

The `can_vibrate` property tells in advance whether the controller has these motors.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	show_window("Rumble Test");
	joystick pad;
	if (!pad.active || !pad.vibrate(20000, 20000, 200)) {
		alert("Info", "No controller with rumble support is connected.");
		return;
	}
	screen_reader_output("Press A for light rumble, B for heavy, X to stop.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (pad.button_pressed(JOYSTICK_BUTTON_A))
			pad.vibrate(0, 40000, 500); // Light motor only
		if (pad.button_pressed(JOYSTICK_BUTTON_B))
			pad.vibrate(50000, 0, 500); // Heavy motor only
		if (pad.button_pressed(JOYSTICK_BUTTON_X))
			pad.vibrate(0, 0, 0); // Stop
	}
}
```
