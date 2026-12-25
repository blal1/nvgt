# get_wheel_suspension_length
Get how far the center of a wheel is below the point where its suspension is attached.

`float physics_vehicle::get_wheel_suspension_length(uint wheel) const;`

## Arguments:
* uint wheel: the number of the wheel, from 0 to `num_wheels` - 1.

## Returns:
float: the length in meters.

## Remarks:
It is short when the vehicle presses the wheel down hard, and at its maximum while the wheel is in the air. A sudden change is a bump in the ground.