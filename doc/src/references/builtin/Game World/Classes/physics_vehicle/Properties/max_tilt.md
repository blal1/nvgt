# max_tilt
How far the vehicle can tilt from upright, in radians. The default is pi, which lets it turn over.

`float physics_vehicle::max_tilt;`

## Remarks:
A value such as 1 keeps a vehicle from ending on its roof. For one with two wheels a small value keeps it from falling over. Upright is the opposite of the direction of gravity.