# get_vertex_contact_normal
Get the direction in which a vertex is pushed by the body it touches.

`vector@ physics_soft_body::get_vertex_contact_normal(uint vertex) const;`

## Arguments:
* uint vertex: the number of the vertex, from 0 to `num_vertices` - 1.

## Returns:
vector@: a direction with a length of 1 that points away from the surface of the other body, or a zero vector if the vertex touches nothing.