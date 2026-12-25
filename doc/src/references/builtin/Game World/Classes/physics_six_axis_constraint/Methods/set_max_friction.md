# set_max_friction
Set the friction of an axis, which slows the bodies down while the motor of that axis is off.

`void physics_six_axis_constraint::set_max_friction(physics_constraint_axis axis, float friction);`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum.
* float friction: the most force in newtons for a translation, or torque in newton meters for a rotation, that the friction can have. The default is 0 for no friction.

## Remarks:
An exception is thrown if the axis is not valid or the friction is negative.