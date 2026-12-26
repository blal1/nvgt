# get_vertex_displacement
Get how far a vertex is from its place in the original shape.

`vector@ physics_soft_body::get_vertex_displacement(uint vertex) const;`

## Arguments:
* uint vertex: the number of the vertex, from 0 to `num_vertices` - 1.

## Returns:
vector@: the distance along each axis in meters.

## Remarks:
The original shape is assumed to have moved along with the pinned vertices, or with all vertices if none is pinned. It is not turned, so this is mainly useful for soft bodies with pinned vertices.