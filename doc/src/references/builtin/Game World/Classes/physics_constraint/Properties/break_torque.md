# break_torque
The torque in newton meters at which the constraint breaks, or 0, the default, if no torque can break it.

`float physics_constraint::break_torque;`

## Remarks:
This works like `break_force`, but with the `torque` property. It lets a door be forced open, for example.