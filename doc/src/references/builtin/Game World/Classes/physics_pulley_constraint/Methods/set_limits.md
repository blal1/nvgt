# set_limits
Set how long the rope can be.

`void physics_pulley_constraint::set_limits(float min_length, float max_length);`

## Arguments:
* float min_length: the shortest length in meters, 0 for a rope. If this is negative, the current length is used.
* float max_length: the longest length in meters. If this is negative, the current length is used.

## Remarks:
A winch can change the length a little in every update. For two equal lengths the rope behaves like a rod that can also push. An exception is thrown if the minimum is greater than the maximum.