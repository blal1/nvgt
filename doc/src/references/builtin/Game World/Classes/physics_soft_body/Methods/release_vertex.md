# release_vertex
Let a pinned vertex move again.

`void physics_soft_body::release_vertex(uint vertex);`

## Arguments:
* uint vertex: the number of the vertex, from 0 to `num_vertices` - 1.

## Remarks:
It gets the mass it was created with. This also works for vertices that were pinned in the settings.