# set_vertex_position
Put a vertex somewhere else at once.

`void physics_soft_body::set_vertex_position(uint vertex, const vector&in position);`

## Arguments:
* uint vertex: the number of the vertex, from 0 to `num_vertices` - 1.
* const vector&in position: the new position in the world.

## Remarks:
The vertex doesn't collide with anything on its way. If it is far from its neighbours, they are pulled towards each other very fast in the next update, so prefer `move_vertex()` or `set_vertex_velocity()`. To move the whole soft body, use `physics_world::set_position()`.