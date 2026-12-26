# get_vertex_mass
Get the mass of a vertex.

`float physics_soft_body_settings::get_vertex_mass(uint vertex) const;`

## Arguments:
* uint vertex: the number of the vertex, from 0 to `num_vertices` - 1.

## Returns:
float: the mass in kilograms, also if the vertex is pinned.