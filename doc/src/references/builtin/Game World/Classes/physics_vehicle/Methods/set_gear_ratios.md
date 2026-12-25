# set_gear_ratios
Set the gears of the vehicle.

`void physics_vehicle::set_gear_ratios(const float[]@ forward, const float[]@ reverse);`

## Arguments:
* const float[]@ forward: for each forward gear, how many times faster than what comes out of the gearbox the engine turns. The first gear has the highest value.
* const float[]@ reverse: the same for each reverse gear, also as positive numbers.

## Remarks:
The default is 2.66, 1.78, 1.3, 1 and 0.74, and 2.9 for reverse. An exception is thrown if one of the arrays is null or empty or if a value is not positive.