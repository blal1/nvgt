# target_angle
The angle the motor moves to while its state is PHYSICS_MOTOR_POSITION, in radians.

`float physics_hinge_constraint::target_angle;`

## Remarks:
The value is kept within the limits. How fast the motor gets there depends on `motor_frequency`.