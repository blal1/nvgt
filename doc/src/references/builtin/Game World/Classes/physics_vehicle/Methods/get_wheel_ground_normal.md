# get_wheel_ground_normal
Get the direction that the ground below a wheel faces.

`vector@ physics_vehicle::get_wheel_ground_normal(uint wheel) const;`

## Arguments:
* uint wheel: the number of the wheel, from 0 to `num_wheels` - 1.

## Returns:
vector@: the direction in the world, `vector(0, 0, 1)` for level ground, or `vector(0, 0, 0)` if the wheel is in the air.