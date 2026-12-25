# is_fixed
Check whether the bodies are kept from moving along an axis or turning around it.

`bool physics_six_axis_constraint::is_fixed(physics_constraint_axis axis) const;`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum.

## Returns:
bool: true if the axis is fixed.

## Remarks:
An exception is thrown if the axis is not valid.