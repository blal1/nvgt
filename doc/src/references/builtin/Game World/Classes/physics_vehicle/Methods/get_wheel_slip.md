# get_wheel_slip
Get how fast a wheel slides over the ground.

`float physics_vehicle::get_wheel_slip(uint wheel) const;`

## Arguments:
* uint wheel: the number of the wheel, from 0 to `num_wheels` - 1.

## Returns:
float: the speed of the tire against the ground in meters per second, or 0 if the wheel is in the air.

## Remarks:
A wheel that rolls without sliding has a value near 0. It becomes high when a wheel spins, is locked by the brakes, or slides to the side in a curve. Use it for the volume of a skidding sound.