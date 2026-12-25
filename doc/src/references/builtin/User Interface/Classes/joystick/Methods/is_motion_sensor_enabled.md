# is_motion_sensor_enabled
Determines whether a motion sensor of the gamepad is turned on.

`bool is_motion_sensor_enabled(motion_sensor_type type) const;`

## Arguments:
* motion_sensor_type type: the kind of sensor, such as `MOTION_SENSOR_GYROSCOPE`.

## Returns:
bool: true if the sensor was turned on with `set_motion_sensor_enabled`, false if it is off, the gamepad doesn't have it or no gamepad is open.
