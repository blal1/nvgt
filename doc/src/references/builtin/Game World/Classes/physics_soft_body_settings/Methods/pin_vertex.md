# pin_vertex
Choose whether a vertex stays where it is.

`void physics_soft_body_settings::pin_vertex(uint vertex, bool pinned = true);`

## Arguments:
* uint vertex: the number of the vertex, from 0 to `num_vertices` - 1.
* bool pinned = true: false to let the vertex move.

## Remarks:
Without pinned vertices a soft body falls to the ground like any other body. Use `physics_soft_body::pin_vertex()` and `physics_soft_body::release_vertex()` to change this later.