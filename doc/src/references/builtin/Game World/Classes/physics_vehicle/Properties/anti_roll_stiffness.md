# anti_roll_stiffness
How strongly the two wheels of each axle are kept at the same height, which makes the vehicle lean less in curves. The default is 1000 newtons per meter.

`float physics_vehicle::anti_roll_stiffness;`

## Remarks:
Set it to 0 to switch it off. This is 0 for a vehicle without pairs of wheels.