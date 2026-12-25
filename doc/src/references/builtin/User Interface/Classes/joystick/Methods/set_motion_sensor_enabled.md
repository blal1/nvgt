# set_motion_sensor_enabled
Turns a motion sensor of the gamepad on or off.

`bool set_motion_sensor_enabled(motion_sensor_type type, bool enabled = true);`

## Arguments:
* motion_sensor_type type: the kind of sensor, such as `MOTION_SENSOR_GYROSCOPE`.
* bool enabled = true: true to turn the sensor on, false to turn it off.

## Returns:
bool: true on success, false if the gamepad doesn't have this sensor, no gamepad is open or an error occurred.

## Remarks:
All sensors are off at first, because they use the battery of the gamepad. Turn on what you need again after every call to `set`, which opens the gamepad anew.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
