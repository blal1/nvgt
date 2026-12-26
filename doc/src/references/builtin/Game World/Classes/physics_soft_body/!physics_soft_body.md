# physics_soft_body
Something in a physics_world that bends, folds or can be pressed in, such as a cloth, a net, a trampoline, a rope or a balloon. Create one with `physics_world::create_soft_body()`.

## Remarks:
A soft body consists of vertices, small points with a mass that fall and collide, and of edges and faces that hold them together. physics_soft_body_settings describes them. The functions `physics_soft_body_cloth_create()`, `physics_soft_body_ball_create()` and `physics_soft_body_rope_create()` make the most common ones.

A vertex can be pinned, so that it stays where it is. This is how you hang up a curtain or fix the border of a trampoline. Pinned vertices can be moved with `move_vertex()`, for example to swing a rope or to open a curtain, and released with `release_vertex()`, for example when a rope is cut.

A soft body is also a body of the world with the id in `body`, which works with most methods of physics_world: rays, shape casts and overlap queries find its faces, `physics_world::set_contact_listener()` reports what touches it, and it can be given a friction, a gravity factor or an impulse, and be removed. A physics_character can walk on it.

For the sounds of a game, `get_contact_depth()` tells how far a body has sunk into a trampoline or a net, `get_vertex_velocity()` how fast a part moves, and `volume` how much a balloon is squeezed.

### Limits
* Only the vertices collide with other bodies, not the faces and edges between them. Something that is smaller than the distance between the vertices slips through, so a cloth needs a spacing that is less than the radius of what lands on it. The same is true for thin edges of other bodies. Pinned vertices don't collide.
* Something that is much heavier than a soft body can push its vertices apart and fall through. A higher mass, more `iterations` and a smaller spacing prevent this.
* A soft body that carries something doesn't fall asleep, and neither does what lies on it.
* Soft bodies don't collide with each other or with themselves.
* Vehicles and constraints can't use a soft body. The wheels of a vehicle go through it. Pin and move vertices instead of using constraints.
* A soft body is always dynamic. `physics_world::set_motion_type()` with another type, `set_shape()`, `move_kinematic()` and `set_sensor()` throw an exception for it. Angular velocities, torques and buoyancy have no effect on it.
* A shape without faces, such as a rope, can't be found with rays or shapes, but `get_closest_vertex()` and `physics_world::get_closest_point()` work.
* The position of the body is the center of its bounding box after the first update. Its rotation stays the same however it turns, so use the positions of the vertices.

The world keeps its soft bodies, so you only need to keep a handle for as long as you want to use one. `physics_world::get_soft_body()` finds it again. Once the body or the world was destroyed, `is_valid` is false, and the handle can still be used safely: properties are 0 or invalid, and changes do nothing.

If extreme settings, such as an enormous pressure, make a soft body fly apart until its positions can't be calculated anymore, it gets its original shape back at the last place where it was fine.

Values that are not valid numbers and vertices that don't exist cause an exception.