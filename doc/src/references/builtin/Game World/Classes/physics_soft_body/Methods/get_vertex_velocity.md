# get_vertex_velocity
Get how fast a vertex moves.

`vector@ physics_soft_body::get_vertex_velocity(uint vertex) const;`

## Arguments:
* uint vertex: the number of the vertex, from 0 to `num_vertices` - 1.

## Returns:
vector@: the velocity in meters per second.

## Remarks:
`physics_world::get_linear_velocity()` returns the average of all vertices.