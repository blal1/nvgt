# num_triangles
The number of triangles in the mesh.

`const uint physics_mesh_shape::num_triangles;`

## Remarks:
Triangles without a surface and duplicates are left out when the shape is created, so this may be less than what was given to `physics_mesh_shape_create()`.