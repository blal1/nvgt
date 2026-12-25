# break_force
The force in newtons at which the constraint breaks, or 0, the default, if no force can break it.

`float physics_constraint::break_force;`

## Remarks:
After each update, a constraint whose `force` is higher than this is removed. Its `broken` property is then true, and the function given to `physics_world::set_constraint_listener()` is called.

Impacts cause very high forces for a moment, so try out which value suits your game. An exception is thrown if the value is negative.