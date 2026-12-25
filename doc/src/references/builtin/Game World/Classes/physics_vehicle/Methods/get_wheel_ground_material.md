# get_wheel_ground_material
Get the material a wheel stands on.

`physics_material@ physics_vehicle::get_wheel_ground_material(uint wheel) const;`

## Arguments:
* uint wheel: the number of the wheel, from 0 to `num_wheels` - 1.

## Returns:
physics_material@: the material, or null if the wheel is in the air or what it stands on has no material.

## Remarks:
For meshes, height fields and compounds this is the material of the part that the wheel touches. Use its `name` to choose the sound of the tires.