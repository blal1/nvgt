# set_fixed
Keep the bodies from moving along an axis or turning around it.

`void physics_six_axis_constraint::set_fixed(physics_constraint_axis axis);`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum.

## Remarks:
The bodies are moved back to where they were on that axis when the constraint was created. To fix them elsewhere, give two equal limits to `set_limits()`. An exception is thrown if the axis is not valid.