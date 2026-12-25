# set_motor_spring
Set how the motor of an axis moves to its target position or angle.

`void physics_six_axis_constraint::set_motor_spring(physics_constraint_axis axis, float frequency, float damping = 1.0f);`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum.
* float frequency: how fast the motor moves to its target. The default of a new constraint is 2.
* float damping = 1.0f: how much the motor avoids swinging past its target, from 0 for not at all to 1.

## Remarks:
The motor pulls like a spring, so a weight that hangs from it keeps it a little away from its target, by about 6 centimeters for a frequency of 2. A higher frequency makes this smaller. An exception is thrown if the axis is not valid or a value is negative.