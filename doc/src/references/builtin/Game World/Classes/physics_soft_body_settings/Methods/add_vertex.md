# add_vertex
Add a point that the soft body consists of.

`uint physics_soft_body_settings::add_vertex(const vector&in position, float mass = 0.1f, bool pinned = false);`

## Arguments:
* const vector&in position: the position relative to the origin of the soft body.
* float mass = 0.1f: the mass in kilograms, between 0.000001 and 1000000.
* bool pinned = false: whether the vertex stays where it is, see `pin_vertex()`.

## Returns:
uint: the number of the vertex, which is 0 for the first.

## Remarks:
The mass of a soft body is that of all its vertices together. Neighbours should have similar masses, as one that is far heavier stretches the edges.