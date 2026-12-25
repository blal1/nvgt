# set_limits
Set how far the slider can move.

`void physics_slider_constraint::set_limits(float min_limit, float max_limit);`

## Arguments:
* float min_limit: the lowest position in meters, not greater than 0. Use `-FLOAT_MAX` for no limit.
* float max_limit: the highest position in meters, not less than 0. Use `FLOAT_MAX` for no limit.

## Remarks:
A slider that is outside of its new limits is moved back into them. An exception is thrown if a limit is out of range.