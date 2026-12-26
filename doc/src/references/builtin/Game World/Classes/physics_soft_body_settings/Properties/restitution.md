# restitution
How much the vertices bounce, from 0 to 1, where 0 is the default.

`float physics_soft_body_settings::restitution;`

## Remarks:
It is replaced when `material` is set, and can be changed later with `physics_world::set_restitution()`.