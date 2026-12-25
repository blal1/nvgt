# get_transform
Get where one of the parts of the compound is.

`physics_transform physics_compound_shape::get_transform(uint index) const;`

## Arguments:
* uint index: the index of the part, from 0 to `num_shapes` - 1.

## Returns:
physics_transform: the position and rotation of the part in the compound.

## Remarks:
An exception is thrown if the index is out of range.