# set_rpm_range
Set how fast the engine can turn.

`void physics_vehicle::set_rpm_range(float min_rpm, float max_rpm);`

## Arguments:
* float min_rpm: the revolutions per minute of the engine when idle.
* float max_rpm: the highest revolutions per minute.

## Remarks:
The speeds at which the automatic gearbox shifts are moved along, so set those afterwards if you want to change them. An exception is thrown if the minimum is negative or not less than the maximum.