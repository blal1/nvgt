# get_constraints
Get the constraints of the world or of a body.

`physics_constraint@[]@ physics_world::get_constraints(const physics_body_id&in body = physics_body_id()) const;`

## Arguments:
* const physics_body_id&in body = physics_body_id(): only return the constraints of this body, or an invalid id for all the constraints of the world.

## Returns:
physics_constraint@[]@: an array of handles, which is empty if there are none.

## Remarks:
The order of the constraints can change when one is removed.

## Example:
```NVGT
void main() {
	physics_world world;
	physics_body_id crate = world.create_and_add_body(physics_box_shape_create(vector(0.5, 0.5, 0.5)), vector(0, 0, 5), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	world.create_point_constraint(physics_body_id(), crate, vector(-0.5, 0, 5.5));
	world.create_point_constraint(physics_body_id(), crate, vector(0.5, 0, 5.5));
	// Cut everything the crate hangs from.
	physics_constraint@[]@ ropes = world.get_constraints(crate);
	for (uint i = 0; i < ropes.length(); i++) ropes[i].remove();
	alert("Ropes", ropes.length() + " were cut, " + world.num_constraints + " are left.");
}
```