# friction
The friction coefficient of this material.

`float friction;`

## Remarks:
Friction controls how much resistance there is to sliding motion. Higher values mean more friction. Typical values range from 0.0 (ice) to 1.0 (rubber). The default is 0.2.

When two bodies collide, the square root of the product of their friction values is used, so one slippery surface is enough to make things slide. A body takes this value when it is created, so changing it later only affects new bodies. Use `physics_world::set_friction()` for one that exists already.
