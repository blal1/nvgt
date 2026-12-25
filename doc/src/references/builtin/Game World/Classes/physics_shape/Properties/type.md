# type
The general category of the shape, a value of the `physics_shape_type` enum.

`const uint8 physics_shape::type;`

## Remarks:
Shapes made by the `physics_*_shape_create()` functions are PHYSICS_SHAPE_CONVEX, apart from planes, meshes, height fields and compounds, which have categories of their own.
