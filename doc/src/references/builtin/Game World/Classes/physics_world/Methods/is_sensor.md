# is_sensor
Check whether a body is a sensor, which reports contacts but lets everything pass through it.

`bool physics_world::is_sensor(const physics_body_id&in id) const;`

## Arguments:
* const physics_body_id&in id: the body to check.

## Returns:
bool: true if the body is a sensor, false if it is solid or doesn't exist.

## Remarks:
See `set_sensor()` for what sensors are used for.
