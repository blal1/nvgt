# joystick
The joystick class allows your game to receive input from gamepads connected to the user's system, and to make them vibrate.

`joystick();`

## Remarks:
When you create a joystick object, NVGT opens the preferred gamepad if it is connected, which is the first one unless you change `preferred_joystick`. To let the user choose a specific controller, use the `list_joysticks` method to get a list of names and then `set` to open one by index. The `active` property tells you whether a gamepad is open and connected.

### Which devices work
Only devices with a known gamepad layout can be used, which includes the usual Xbox, PlayStation and Nintendo controllers and most others that imitate them. Flight sticks, steering wheels and unknown devices are not listed or opened. The global function `joystick_count(false)` counts those as well.

As the layout is always the same, the buttons have the same numbers on every brand of controller. Use the constants of the `joystick_control_type` enum, such as `JOYSTICK_BUTTON_A` for the bottom face button.

### When the state changes
The state of the gamepad is updated when NVGT processes events, which happens in `wait()` and `refresh_window()`. Therefore, call `wait()` once per iteration of your loop and check the gamepad after it.

The results of `button_pressed`, `button_released`, `buttons_pressed` and `buttons_released` only last until the next update. This differs from `key_pressed()`, which remembers a key press while the key is held. If your code calls `wait()` several times before it looks at the gamepad, it will miss presses. The `legacy_input_mode` property has no effect on this class.

### Axes and triggers
* The left stick is read with `x` and `y`, and the right stick with `r_x` and `r_y`. Values go from 0 to 65535 and the center is 32768. Smaller values mean left or up, larger values mean right or down.
* The triggers are read with `slider_1` and `slider_2`, from 0 when released to about 65535 when fully pulled.
* A stick that nobody touches rarely rests at exactly 32768, so ignore small distances from the center. The example ignores everything up to a quarter of the way.
* While no gamepad is open, these properties return 0, which looks like a stick held to the upper left. Check `active` first.

### Motion sensors
Some controllers measure how they are moved and turned. Turn on the accelerometer or gyroscope with `set_motion_sensor_enabled`, then read it with `get_motion`. For the sensors of a phone, see the `motion_sensor` class.

### Connecting and disconnecting
If the open gamepad is disconnected, `active` becomes false. A joystick object doesn't open a gamepad that is connected later by itself. Call `set(0)` from time to time while `active` is false, as the example does, to pick it up.

### Differences from BGT
Scripts written for BGT need to be adjusted, because axes went from -1000 to 1000 there, and hats were numbered from 1 and reported in hundredths of a degree. The velocity, acceleration and force properties exist for compatibility only and always return 0. On the other hand, the vibration, light, battery and controller type features are new in NVGT.

## Example:
```NVGT
// Converts an axis value to a direction, ignoring small movements around the center.
int axis_direction(int value) {
	if (value < 32768 - 8192) return -1;
	if (value > 32768 + 8192) return 1;
	return 0;
}
void main() {
	int position = 10;
	timer step_timer, connection_timer;
	show_window("Gamepad example");
	joystick pad;
	bool was_active = pad.active;
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output(was_active ? "Using " + pad.name + ". Walk with the left stick or the d-pad, jump with the bottom face button, and press escape to exit." : "Please connect a gamepad, or press escape to exit.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		// Try to open a gamepad once per second while there is none.
		if (!pad.active && connection_timer.elapsed >= 1000) {
			connection_timer.restart();
			pad.set(0);
		}
		if (pad.active != was_active) {
			was_active = pad.active;
			screen_reader_output(was_active ? pad.name + " connected" : "Gamepad disconnected", true);
		}
		if (!pad.active) continue;
		if (pad.button_pressed(JOYSTICK_BUTTON_A)) {
			screen_reader_output("Jump!", true);
			pad.vibrate(20000, 40000, 150);
		}
		if (step_timer.elapsed < 300) continue;
		int direction = axis_direction(pad.x);
		if (pad.button_down(JOYSTICK_CONTROL_DPAD_LEFT)) direction = -1;
		if (pad.button_down(JOYSTICK_CONTROL_DPAD_RIGHT)) direction = 1;
		if (direction == 0) continue;
		step_timer.restart();
		position = clamp(position + direction, 0, 20);
		screen_reader_output(position + "", true);
	}
}
```
