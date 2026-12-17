# vibrate
Activates the controller's rumble motors.

`bool vibrate(uint16 low_frequency, uint16 high_frequency, int duration);`

## Arguments:
* uint16 low_frequency: intensity of the low-frequency (heavy) motor, 0 to 65535.
* uint16 high_frequency: intensity of the high-frequency (light) motor, 0 to 65535.
* int duration: how long to vibrate in milliseconds.

## Returns:
bool: true if vibration was started successfully, false otherwise.

## Remarks:
Most modern controllers have two rumble motors: a heavy one that creates deep, powerful vibrations, and a lighter one for subtle feedback. By adjusting the intensity of each motor independently, you can create a wide variety of haptic effects.

Pass 0 for both frequencies to stop any ongoing vibration. Check the `can_vibrate` property to see if rumble is supported.

## Example:
```NVGT
void main() {
	show_window("Rumble Test");
	joystick pad;
	if (!pad.active || !pad.can_vibrate) {
		alert("Info", "No controller with rumble support.");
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
