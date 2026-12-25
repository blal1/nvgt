# get_max_limit
Get the highest position or angle that an axis can have.

`float physics_six_axis_constraint::get_max_limit(physics_constraint_axis axis) const;`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum.

## Returns:
float: the limit in meters or radians.

## Remarks:
For a free axis this is a very high number, or pi for a rotation. Use `is_free()` to check for that. An exception is thrown if the axis is not valid.