# get_wheel_ground_body
Get the body a wheel stands on.

`physics_body_id physics_vehicle::get_wheel_ground_body(uint wheel) const;`

## Arguments:
* uint wheel: the number of the wheel, from 0 to `num_wheels` - 1.

## Returns:
physics_body_id: the id of the body, which is invalid if the wheel is in the air.