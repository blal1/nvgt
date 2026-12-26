# get_vertex_contact_body
Get the body that a vertex touched in the last update.

`physics_body_id physics_soft_body::get_vertex_contact_body(uint vertex) const;`

## Arguments:
* uint vertex: the number of the vertex, from 0 to `num_vertices` - 1.

## Returns:
physics_body_id: the body, or an invalid id if the vertex touches nothing.

## Remarks:
If a vertex touches several bodies, this is the one it is deepest in. Sensors are only listed by `get_touching_bodies()`.