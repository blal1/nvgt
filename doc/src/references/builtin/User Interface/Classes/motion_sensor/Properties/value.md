# value
The latest values of the three axes of the sensor.

`vector@ value { get; }`

## Remarks:
Accelerometers measure in meters per second squared and gyroscopes in radians per second. What the axes mean is explained in the documentation of the `motion_sensor_type` enum.

All values are 0 if no sensor is open, and until the first measurement arrives shortly after opening one. They are updated in `wait()` and `refresh_window()`.
