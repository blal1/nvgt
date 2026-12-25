# supported
Whether the character has ground under its feet.

`const bool physics_character::supported;`

## Remarks:
This is the usual check for whether a character may jump or is falling. It is true when `ground_state` is PHYSICS_GROUND_STATE_ON_GROUND or PHYSICS_GROUND_STATE_ON_STEEP_GROUND, so it is also true while the character slides down a slope steeper than `max_slope_angle`. If characters shouldn't be able to jump there, check `ground_state` instead.
