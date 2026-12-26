# get_soft_body
Find the soft body that an id belongs to.

`physics_soft_body@ physics_world::get_soft_body(const physics_body_id&in body) const;`

## Arguments:
* const physics_body_id&in body: the body, such as one that was hit by a ray.

## Returns:
physics_soft_body@: the soft body, or null if the body is not a soft one.