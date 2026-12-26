# add_edge
Keep two vertices at the distance they have now.

`void physics_soft_body_settings::add_edge(uint vertex1, uint vertex2, float compliance = 0.0f);`

## Arguments:
* uint vertex1: the number of the first vertex.
* uint vertex2: the number of the second vertex.
* float compliance = 0.0f: how much the edge can be stretched, 0 for as little as possible.

## Remarks:
The edges of faces are created without this. An exception is thrown if a vertex doesn't exist, or if both are the same or in the same place.