# get_vehicle
Find the vehicle that a body belongs to.

`physics_vehicle@ physics_world::get_vehicle(const physics_body_id&in body) const;`

## Arguments:
* const physics_body_id&in body: the body, such as one that was hit by a ray.

## Returns:
physics_vehicle@: the vehicle, or null if the body is not that of a vehicle.