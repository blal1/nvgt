# motion_sensor_type
The kinds of motion sensors in phones and gamepads.

* MOTION_SENSOR_INVALID = -1: No sensor.
* MOTION_SENSOR_UNKNOWN = 0: A sensor of another kind, which NVGT can't open.
* MOTION_SENSOR_ACCELEROMETER = 1: Measures acceleration, including gravity, in meters per second squared.
* MOTION_SENSOR_GYROSCOPE = 2: Measures how fast the device turns, in radians per second.
* MOTION_SENSOR_ACCELEROMETER_LEFT = 3: The accelerometer of a left Joy-Con or of a Wii nunchuk.
* MOTION_SENSOR_GYROSCOPE_LEFT = 4: The gyroscope of a left Joy-Con.
* MOTION_SENSOR_ACCELEROMETER_RIGHT = 5: The accelerometer of a right Joy-Con.
* MOTION_SENSOR_GYROSCOPE_RIGHT = 6: The gyroscope of a right Joy-Con.

## Remarks:
These values are used by the `motion_sensor` class, for the sensors of the device that the game runs on, and by methods of the `joystick` class such as `get_motion`, for those of a gamepad.

### Axes
Imagine that you hold the gamepad in front of you as usual, or the phone upright with the screen towards you.
* x goes from left to right.
* y goes from bottom to top.
* z goes from far away towards you.

The axes belong to the device and turn with it. On a phone they also stay the same when the game is played in landscape orientation.

### Accelerometer
A device that isn't moving measures gravity, which is about 9.8, on the axis that points up. For example, a phone that lies on a table with its screen up has a z of about 9.8. If you then lower its right edge, x becomes negative, and if you lower its left edge, x becomes positive. This makes the accelerometer good for steering by tilting, and for recognizing that the device is shaken.

### Gyroscope
Each value is the speed of the rotation around that axis, and is about 0 while the device isn't turning. It is positive if the rotation is counterclockwise for somebody who looks at the device from the positive end of the axis. Therefore, x is positive when the top edge tips towards you, y when the device turns to the left, and z when it rolls to the left. To find out how far the device has turned, multiply the values by the time that has passed in seconds and add them up. Small errors add up as well, so let the player set the starting position again.
