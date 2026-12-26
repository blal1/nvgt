# get_closest_vertex
Find the vertex that is closest to a point.

`int physics_soft_body::get_closest_vertex(const vector&in point) const;`

## Arguments:
* const vector&in point: a position in the world.

## Returns:
int: the number of the vertex, or -1 if the soft body no longer exists.

## Remarks:
This includes pinned vertices.