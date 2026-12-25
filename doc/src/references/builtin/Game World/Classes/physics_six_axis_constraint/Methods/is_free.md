# is_free
Check whether the bodies can move along an axis or turn around it without limits.

`bool physics_six_axis_constraint::is_free(physics_constraint_axis axis) const;`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum.

## Returns:
bool: true if there are no limits.

## Remarks:
An exception is thrown if the axis is not valid.