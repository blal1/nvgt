# gear
The current gear: 1 for the first, 0 for neutral and -1 for the first reverse gear.

`int physics_vehicle::gear;`

## Remarks:
It can only be set if `automatic` is false. An exception is thrown otherwise, or if there is no such gear.