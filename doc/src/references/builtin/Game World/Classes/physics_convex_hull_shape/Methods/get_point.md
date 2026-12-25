# get_point
Get one of the corners of the hull.

`vector@ physics_convex_hull_shape::get_point(uint index) const;`

## Arguments:
* uint index: which corner, from 0 to `num_points` - 1.

## Returns:
vector@: the position of the corner, in the coordinates that the hull was created with.

## Remarks:
The corners are not in the order in which they were given to `physics_convex_hull_shape_create()`. An exception is thrown if the index is out of range.