# speed
How fast the vehicle moves forward in meters per second. It is negative when it moves backwards.

`const float physics_vehicle::speed;`

## Remarks:
Multiply this by 3.6 for kilometers per hour. Movement to the side doesn't count, see `physics_world::get_linear_velocity()`.