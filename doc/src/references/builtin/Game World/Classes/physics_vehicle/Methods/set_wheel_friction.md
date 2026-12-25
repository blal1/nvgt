# set_wheel_friction
Set how well the tire of a wheel grips.

`void physics_vehicle::set_wheel_friction(uint wheel, float friction);`

## Arguments:
* uint wheel: the number of the wheel, from 0 to `num_wheels` - 1.
* float friction: the new friction, where 1 is normal and 0 is no grip at all.

## Remarks:
Lower it for a flat tire or a driver who ran over oil. An exception is thrown if there is no such wheel or the friction is negative.