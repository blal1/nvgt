# pin_vertex
Make a vertex stay where it is.

`void physics_soft_body::pin_vertex(uint vertex);`

## Arguments:
* uint vertex: the number of the vertex, from 0 to `num_vertices` - 1.

## Remarks:
The vertex stops at once. Nothing moves it anymore except for `move_vertex()`, `set_vertex_position()` and `set_vertex_velocity()`, and it no longer collides with anything. Use `release_vertex()` to undo this.