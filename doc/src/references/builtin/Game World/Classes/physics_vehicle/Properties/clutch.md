# clutch
How far the clutch pedal is pressed, from 0 to 1. At 1 the engine is not connected to the wheels.

`float physics_vehicle::clutch;`

## Remarks:
It can only be set if `automatic` is false, otherwise an exception is thrown.