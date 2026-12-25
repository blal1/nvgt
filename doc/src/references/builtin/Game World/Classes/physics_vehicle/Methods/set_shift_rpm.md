# set_shift_rpm
Set when the automatic gearbox shifts.

`void physics_vehicle::set_shift_rpm(float down, float up);`

## Arguments:
* float down: shift down when the engine turns slower than this, in revolutions per minute.
* float up: shift up when it turns faster than this.

## Remarks:
Leave enough space between the two, as the engine turns slower after shifting up. An exception is thrown if down is not less than up, or if they are not between `min_rpm` and `max_rpm`.