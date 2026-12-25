# num_points
The number of corners of the hull.

`const uint physics_convex_hull_shape::num_points;`

## Remarks:
This may be less than the number of points given to `physics_convex_hull_shape_create()`, as points inside of the hull are not part of it. A hull has at most 256 corners.