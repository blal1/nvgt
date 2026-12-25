# get_wheel_angular_velocity
Get how fast a wheel turns.

`float physics_vehicle::get_wheel_angular_velocity(uint wheel) const;`

## Arguments:
* uint wheel: the number of the wheel, from 0 to `num_wheels` - 1.

## Returns:
float: the speed in radians per second, positive if the wheel turns forward.