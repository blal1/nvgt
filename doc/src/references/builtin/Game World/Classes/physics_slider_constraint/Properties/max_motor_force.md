# max_motor_force
The highest force of the motor, in newtons. The default is FLOAT_MAX for no limit.

`float physics_slider_constraint::max_motor_force;`

## Remarks:
A motor that lifts something must be stronger than its weight, which is 9.81 newtons per kilogram. If it is weaker, the lift goes down.