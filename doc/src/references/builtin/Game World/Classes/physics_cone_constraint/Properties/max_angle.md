# max_angle
The highest angle between the axes of the two bodies in radians, from 0 to pi.

`float physics_cone_constraint::max_angle;`

## Remarks:
A constraint that is outside of its new limit is moved back into it. An angle near 0 is only kept to within a few degrees, so use a hinge if the axis must not tilt at all. An exception is thrown if the angle is out of range.