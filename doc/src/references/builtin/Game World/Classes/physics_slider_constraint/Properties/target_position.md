# target_position
The position the motor moves to while its state is PHYSICS_MOTOR_POSITION, in meters.

`float physics_slider_constraint::target_position;`

## Remarks:
The value is kept within the limits. How fast the motor gets there depends on `motor_frequency`.