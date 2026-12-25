# has_motion_sensor
Determines whether the gamepad has a certain motion sensor.

`bool has_motion_sensor(motion_sensor_type type) const;`

## Arguments:
* motion_sensor_type type: the kind of sensor, such as `MOTION_SENSOR_GYROSCOPE`.

## Returns:
bool: true if the gamepad has this sensor, false if it doesn't or if no gamepad is open.

## Remarks:
PlayStation 4, PlayStation 5 and Nintendo Switch controllers usually have an accelerometer and a gyroscope. Xbox controllers have neither.

A sensor must be turned on with `set_motion_sensor_enabled` before it can be read with `get_motion`.
