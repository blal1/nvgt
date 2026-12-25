# get_motion
Retrieves the latest values of a motion sensor of the gamepad.

`vector@ get_motion(motion_sensor_type type) const;`

## Arguments:
* motion_sensor_type type: the kind of sensor, such as `MOTION_SENSOR_GYROSCOPE`.

## Returns:
vector: the values of the three axes, in meters per second squared for accelerometers and in radians per second for gyroscopes. All are 0 if the sensor is off or missing or if no gamepad is open.

## Remarks:
Turn the sensor on with `set_motion_sensor_enabled` first. The values are updated in `wait()` and `refresh_window()`, like the buttons.

The meaning of the axes is explained in the documentation of the `motion_sensor_type` enum.

Not everybody can move a gamepad freely, so always offer another way to do the same.

## Example:
```NVGT
void main() {
	show_window("Turn the gamepad");
	joystick pad;
	if (!pad.set_motion_sensor_enabled(MOTION_SENSOR_GYROSCOPE)) {
		alert("Info", "No gamepad with a gyroscope is connected.");
		return;
	}
	screen_reader_output("Turn the gamepad to the left or right. Press the bottom face button to make the current direction the front, or escape to exit.", true);
	float angle = 0; // In degrees, positive to the right.
	int last_step = 0;
	timer frame_timer;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		float seconds = frame_timer.elapsed / 1000.0;
		frame_timer.restart();
		angle -= pad.get_motion(MOTION_SENSOR_GYROSCOPE).y * seconds * 180 / 3.14159;
		if (pad.button_pressed(JOYSTICK_BUTTON_A)) angle = 0;
		int step = int(round(angle / 15, 0));
		if (step == last_step) continue;
		last_step = step;
		screen_reader_output(step == 0 ? "front" : abs(step * 15) + (step < 0 ? " left" : " right"), true);
	}
}
```
