# max_steer_angle
How far the wheel turns to the side when the steering is at its end, in radians. The default is 0 for a wheel that is not steered.

`float physics_wheel_settings::max_steer_angle;`

## Remarks:
A negative angle steers the opposite way, such as for the rear wheels of a forklift. It must be between -pi / 2 and pi / 2.