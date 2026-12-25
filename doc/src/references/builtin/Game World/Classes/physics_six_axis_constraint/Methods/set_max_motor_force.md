# set_max_motor_force
Set the strength of the motor of an axis.

`void physics_six_axis_constraint::set_max_motor_force(physics_constraint_axis axis, float force);`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum.
* float force: the highest force in newtons for a translation, or torque in newton meters for a rotation. By default a motor is as strong as it needs to be.

## Remarks:
An exception is thrown if the axis is not valid or the force is negative.