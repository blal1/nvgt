# set_led
Sets the LED color on controllers that support it.

`bool set_led(uint8 red, uint8 green, uint8 blue);`

## Arguments:
* uint8 red: the red component of the color (0-255).
* uint8 green: the green component of the color (0-255).
* uint8 blue: the blue component of the color (0-255).

## Returns:
bool: true if the LED color was set successfully, false if the controller doesn't support LED control or an error occurred.

## Remarks:
Some controllers, particularly PlayStation 4 (DualShock 4) and PlayStation 5 (DualSense) controllers, have a light bar that can be programmed to display different colors. Use this method to change the light color for visual feedback.

Not all controllers support this feature. Check the `has_led` property to see if LED control is available on the current controller.

## Example:
```NVGT
void main() {
	show_window("LED Test");
	joystick pad;
	if (!pad.active) return;
	if (!pad.has_led) {
		screen_reader_output("This controller doesn't support LED control.", true);
		return;
	}
	// Cycle through colors
	pad.set_led(255, 0, 0); // Red
	wait(1000);
	pad.set_led(0, 255, 0); // Green
	wait(1000);
	pad.set_led(0, 0, 255); // Blue
	wait(1000);
	pad.set_led(255, 255, 255); // White
}
```
