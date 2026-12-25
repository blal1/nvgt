# get_max_motor_force
Get the strength of the motor of an axis.

`float physics_six_axis_constraint::get_max_motor_force(physics_constraint_axis axis) const;`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum.

## Returns:
float: the highest force in newtons for a translation, or torque in newton meters for a rotation.

## Remarks:
An exception is thrown if the axis is not valid.