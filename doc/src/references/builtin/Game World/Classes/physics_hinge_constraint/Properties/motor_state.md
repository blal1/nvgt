# motor_state
What the motor does, a value of the `physics_motor_state` enum. The default is PHYSICS_MOTOR_OFF.

`physics_motor_state physics_hinge_constraint::motor_state;`

## Remarks:
Set `target_angular_velocity` for PHYSICS_MOTOR_VELOCITY and `target_angle` for PHYSICS_MOTOR_POSITION, and `max_motor_torque` if the motor should not be unlimited in its strength.

The motor moves the second body relative to the first one.