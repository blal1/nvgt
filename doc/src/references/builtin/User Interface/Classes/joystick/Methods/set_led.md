# set_led
Sets the color of the light on controllers that have one.

`bool set_led(uint8 red, uint8 green, uint8 blue);`

## Arguments:
* uint8 red: the red component of the color (0-255).
* uint8 green: the green component of the color (0-255).
* uint8 blue: the blue component of the color (0-255).

## Returns:
bool: true if the color was set successfully, false if the controller doesn't support it, no controller is open or an error occurred.

## Remarks:
Some controllers, particularly PlayStation 4 (DualShock 4) and PlayStation 5 (DualSense) controllers, have a light that can show different colors.

To find out in advance whether the controller has such a light, check the `has_led` property.

Never use the light as the only way to tell the player something, because many players can't see it.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	show_window("Light test");
	joystick pad;
	if (!pad.has_led || !pad.set_led(255, 0, 0)) {
		alert("Info", "No gamepad with a light that can be controlled is connected.");
		return;
	}
	screen_reader_output("The light is red.", true);
	wait(2000);
	pad.set_led(0, 255, 0);
	screen_reader_output("The light is green.", true);
	wait(2000);
	pad.set_led(0, 0, 255);
	screen_reader_output("The light is blue.", true);
	wait(2000);
}
```
