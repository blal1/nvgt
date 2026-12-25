# get_wheel_steer_angle
Get how far a wheel is turned to the side by the steering.

`float physics_vehicle::get_wheel_steer_angle(uint wheel) const;`

## Arguments:
* uint wheel: the number of the wheel, from 0 to `num_wheels` - 1.

## Returns:
float: the angle in radians, positive for right.