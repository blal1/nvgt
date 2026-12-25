# set_limits_spring
Make the limits of a translation give way like a spring.

`void physics_six_axis_constraint::set_limits_spring(physics_constraint_axis axis, float frequency, float damping = 1.0f);`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum. It must be one of the translations.
* float frequency: how often the spring would swing back and forth in a second. Low values make it soft, and 0 makes the limits hard again.
* float damping = 1.0f: how fast the swinging stops, from 0 for never to 1 for at once.

## Remarks:
This is useful for the suspension of something heavy or a soft stop at the end of a rail. An exception is thrown if the axis is a rotation or not valid, or if a value is negative.