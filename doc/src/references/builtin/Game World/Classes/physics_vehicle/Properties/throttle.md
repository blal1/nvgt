# throttle
How far the driver presses the gas pedal, from 0 to 1, or to -1 to drive backwards.

`float physics_vehicle::throttle;`

## Remarks:
Negative values only work with an automatic gearbox. If the vehicle still rolls the other way, it brakes first and then turns around. With a manual gearbox, choose a reverse gear instead. Values out of range are set to the nearest that is in range.