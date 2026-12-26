# move_vertex
Move a pinned vertex to a position during the next update, and pull along what is attached to it.

`void physics_soft_body::move_vertex(uint vertex, const vector&in position, float delta_time);`

## Arguments:
* uint vertex: the number of the vertex, from 0 to `num_vertices` - 1.
* const vector&in position: where the vertex should be.
* float delta_time: how long the next update lasts in seconds, usually the value you pass to `physics_world::update()`.

## Remarks:
Call this before each update for as long as the vertex should move. It stops after one update. For large distances use small steps, as the rest of the soft body is pulled with the same speed.

An exception is thrown if the vertex isn't pinned.