# convex_radius
How much the edges of the hull are rounded in collisions.

`const float physics_convex_hull_shape::convex_radius;`

## Remarks:
This may be less than what was given to `physics_convex_hull_shape_create()`, as it is lowered for a hull that is too thin or has sharp edges.