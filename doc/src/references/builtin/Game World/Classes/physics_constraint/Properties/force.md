# force
The force in newtons that the constraint needed in the last update to hold its bodies.

`const float physics_constraint::force;`

## Remarks:
For a rope from which something hangs at rest, this is its weight: the mass multiplied by 9.81. The force of a motor and friction are not included. If the update had several collision steps, this is that of the last one.

This can be used for sounds, such as the creaking of a rope under load.