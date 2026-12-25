# is_wheel_on_ground
Check whether a wheel touches the ground.

`bool physics_vehicle::is_wheel_on_ground(uint wheel) const;`

## Arguments:
* uint wheel: the number of the wheel, from 0 to `num_wheels` - 1.

## Returns:
bool: true if the wheel stood on something in the last update.

## Remarks:
A wheel that was in the air and now touches the ground has landed, which is a good moment for a sound.