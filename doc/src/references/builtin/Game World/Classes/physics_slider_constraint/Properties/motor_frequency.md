# motor_frequency
How quickly the motor moves to `target_position`, as the frequency of a spring in hertz. The default is 2.

`float physics_slider_constraint::motor_frequency;`

## Remarks:
A higher frequency makes the motor faster and stiffer. It should be less than half the number of updates per second. Under a weight, the motor stays below its target by 9.81 / (2 * pi * frequency)^2 meters, which is 6 centimeters for the default. This has no effect in the state PHYSICS_MOTOR_VELOCITY.