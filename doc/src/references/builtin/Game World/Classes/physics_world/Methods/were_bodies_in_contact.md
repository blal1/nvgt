# were_bodies_in_contact
Check whether two bodies were touching at the last update.

`bool physics_world::were_bodies_in_contact(const physics_body_id&in a, const physics_body_id&in b) const;`

## Arguments:
* const physics_body_id&in a: the first body.
* const physics_body_id&in b: the second body.

## Returns:
bool: true if the bodies were in contact. Bodies that have fallen asleep count as not in contact, even if one rests on the other. This is different for a soft body, which keeps its contacts while it sleeps.

## Remarks:
To be told when contacts start and end rather than checking, use `set_contact_listener()`.

## Example:
```NVGT
void main() {
	physics_world world;
	physics_body_id plate = world.create_and_add_body(physics_box_shape_create(vector(1, 1, 0.1)), vector(0, 0, 0), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	physics_body_id crate = world.create_and_add_body(physics_box_shape_create(vector(0.3, 0.3, 0.3)), vector(0, 0, 1), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	for (int i = 1; i <= 120; i++) {
		world.update(1.0 / 60);
		if (world.were_bodies_in_contact(plate, crate)) {
			alert("Pressure plate", "The crate landed on it in step " + i);
			break;
		}
	}
}
```
