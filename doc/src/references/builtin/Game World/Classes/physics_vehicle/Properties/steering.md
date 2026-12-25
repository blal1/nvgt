# steering
How far the driver turns the steering wheel, from -1 for left to 1 for right.

`float physics_vehicle::steering;`

## Remarks:
Wheels turn at once when this changes. Change it a little in every update if the keyboard is used, so that the vehicle does not become unstable at high speeds.