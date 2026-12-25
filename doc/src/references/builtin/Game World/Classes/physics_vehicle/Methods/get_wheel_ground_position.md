# get_wheel_ground_position
Get where a wheel touches the ground.

`vector@ physics_vehicle::get_wheel_ground_position(uint wheel) const;`

## Arguments:
* uint wheel: the number of the wheel, from 0 to `num_wheels` - 1.

## Returns:
vector@: the position in the world, or `vector(0, 0, 0)` if the wheel is in the air.