# set_limits
Set the range of distances the constraint allows.

`void physics_distance_constraint::set_limits(float min_distance, float max_distance);`

## Arguments:
* float min_distance: the shortest distance in meters. If negative, the current distance is used, or the maximum if that is shorter.
* float max_distance: the longest distance in meters. If negative, the current distance is used, or the minimum if that is longer.

## Remarks:
Shorten the distance step by step over several updates to pull something in with a winch, as a sudden change pulls very hard. An exception is thrown if the minimum is greater than the maximum.