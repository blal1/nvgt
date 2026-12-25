# restitution
The restitution (bounciness) of this material.

`float restitution;`

## Remarks:
Restitution controls how much energy is preserved when objects collide. A value of 0.0 means no bounce (like clay), while 1.0 means a perfect bounce. The default is 0.0.

When two bodies collide, the higher of their restitution values is used, so a rubber ball also bounces on a concrete floor. A body takes this value when it is created, so changing it later only affects new bodies. Use `physics_world::set_restitution()` for one that exists already.
