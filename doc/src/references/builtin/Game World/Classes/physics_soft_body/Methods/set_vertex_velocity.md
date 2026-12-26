# set_vertex_velocity
Set how fast a vertex moves.

`void physics_soft_body::set_vertex_velocity(uint vertex, const vector&in velocity);`

## Arguments:
* uint vertex: the number of the vertex, from 0 to `num_vertices` - 1.
* const vector&in velocity: the velocity in meters per second.

## Remarks:
A free vertex is slowed down by its neighbours. A pinned vertex keeps the velocity until you set another.

To push the whole soft body, use `physics_world::add_impulse()`. If a point is given to that method, the free vertex closest to it gets the impulse.