# get_contact_depth
Get how far a body has pushed the soft body in.

`float physics_soft_body::get_contact_depth(const physics_body_id&in body) const;`

## Arguments:
* const physics_body_id&in body: the body to check, such as that of a player who stands on a trampoline.

## Returns:
float: the depth in meters, or 0 if the body doesn't touch the soft body.

## Remarks:
This is the largest distance that a vertex touched by the body has moved away from its original place, in the direction in which the body pushes. It suits soft bodies with pinned vertices, such as a net or a trampoline, and includes how far these hang down by their own weight. Because a soft body that isn't pinned can turn, the result means little for one, so compare its `volume` instead.

A sensor has no depth.