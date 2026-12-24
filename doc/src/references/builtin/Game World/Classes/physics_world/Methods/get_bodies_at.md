# get_bodies_at
Find every body that contains a point.

`physics_body_id[]@ physics_world::get_bodies_at(const vector&in point, const physics_body_id&in ignore = physics_body_id()) const;`

## Arguments:
* const vector&in point: the point in the world.
* const physics_body_id&in ignore = physics_body_id(): a body to leave out.

## Returns:
physics_body_id[]@: the bodies the point is inside of, which is empty if there are none.

## Remarks:
All shapes are solid here. To look in an area instead of a single point, use `get_overlapping_bodies()`.
