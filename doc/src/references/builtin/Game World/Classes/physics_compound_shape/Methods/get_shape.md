# get_shape
Get one of the parts of the compound.

`physics_shape@ physics_compound_shape::get_shape(uint index) const;`

## Arguments:
* uint index: the index of the part, from 0 to `num_shapes` - 1, in the order in which the parts were given to `physics_compound_shape_create()`.

## Returns:
physics_shape@: the part.

## Remarks:
Cast the handle to get at the properties of a specific kind of shape, such as `cast<physics_mesh_shape>(compound.get_shape(0))`. An exception is thrown if the index is out of range.