# get_max_friction
Get the friction of an axis.

`float physics_six_axis_constraint::get_max_friction(physics_constraint_axis axis) const;`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum.

## Returns:
float: the friction in newtons for a translation, or in newton meters for a rotation.

## Remarks:
An exception is thrown if the axis is not valid.