# is_valid
Whether the constraint still exists in its world.

`const bool physics_constraint::is_valid;`

## Remarks:
This becomes false when the constraint is removed, when it breaks, and when one of its bodies or the world is destroyed. A constraint that was removed can't be added again, create a new one instead.