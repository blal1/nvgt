# get_touching_bodies
Get every body that touched the soft body in the last update.

`physics_body_id[]@ physics_soft_body::get_touching_bodies() const;`

## Returns:
physics_body_id[]@: the ids of the bodies, including sensors.

## Remarks:
A soft body that has fallen asleep keeps its contacts.