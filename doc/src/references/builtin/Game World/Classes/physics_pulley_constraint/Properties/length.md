# length
The current length of the rope in meters.

`const float physics_pulley_constraint::length;`

## Remarks:
This is the distance from the first body to its fixed point, plus the distance from the second body to its fixed point multiplied by `ratio`. While the rope is slack, it is less than `max_length`.