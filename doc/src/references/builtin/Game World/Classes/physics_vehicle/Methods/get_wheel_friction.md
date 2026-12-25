# get_wheel_friction
Get how well the tire of a wheel grips.

`float physics_vehicle::get_wheel_friction(uint wheel) const;`

## Arguments:
* uint wheel: the number of the wheel, from 0 to `num_wheels` - 1.

## Returns:
float: the friction, 1 by default.