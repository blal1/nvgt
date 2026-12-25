# motor_frequency
How quickly the motor moves to `target_angle`, as the frequency of a spring in hertz. The default is 2.

`float physics_hinge_constraint::motor_frequency;`

## Remarks:
A higher frequency makes the motor faster and stiffer. It should be less than half the number of updates per second. This has no effect in the state PHYSICS_MOTOR_VELOCITY.