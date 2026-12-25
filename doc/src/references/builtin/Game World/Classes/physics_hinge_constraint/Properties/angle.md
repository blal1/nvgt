# angle
The current angle of the hinge in radians, from -pi to pi.

`const float physics_hinge_constraint::angle;`

## Remarks:
The angle is 0 in the position the bodies had when the constraint was created. It grows when the second body turns counterclockwise around the axis, as seen from the side the axis points to.