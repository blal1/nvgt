# open
Opens a sensor of the device that the game runs on.

`bool open(motion_sensor_type type);`

## Arguments:
* motion_sensor_type type: the kind of sensor to open, `MOTION_SENSOR_ACCELEROMETER` or `MOTION_SENSOR_GYROSCOPE`.

## Returns:
bool: true if the sensor was opened, false if the device has no such sensor or an error occurred.

## Remarks:
A sensor that this object had already opened is closed first, even if the new one can't be opened. If the device has several sensors of the same kind, the first one that works is used.
