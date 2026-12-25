# angles
How far the second body is turned around each axis of the constraint in radians, compared with the moment the constraint was created.

`const vector@ physics_six_axis_constraint::angles;`

## Remarks:
These are the angles that the limits apply to, from -pi to pi. An angle grows when the second body turns counterclockwise around the axis, as seen from the side the axis points to. If the body is turned around several axes at once, the angles can't simply be applied one after the other. Use `physics_world::get_rotation()` for the exact rotation.