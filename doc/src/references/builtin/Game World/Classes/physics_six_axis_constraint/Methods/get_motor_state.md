# get_motor_state
Get what the motor of an axis does.

`physics_motor_state physics_six_axis_constraint::get_motor_state(physics_constraint_axis axis) const;`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum.

## Returns:
physics_motor_state: the state of the motor.

## Remarks:
An exception is thrown if the axis is not valid.