# destroy_body
Free a body, removing it from the world if it is still in it.

`void physics_world::destroy_body(const physics_body_id&in id);`

## Arguments:
* const physics_body_id&in id: the body to operate on, as returned by `create_and_add_body()`.

## Remarks:
The id can't be used again afterwards. Any user data attached to the body is released. Nothing happens if the body doesn't exist.

The body of a physics_character is not destroyed by this, but when the last handle to the character is released.

## Example:
```NVGT
void main() {
	physics_world world;
	physics_body_id crate = world.create_and_add_body(physics_box_shape_create(vector(0.5, 0.5, 0.5)), vector(0, 0, 0), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	alert("Before", world.num_bodies + " body"); // 1 body
	world.remove_body(crate); // A body must be removed first. remove_and_destroy_body does both.
	world.destroy_body(crate);
	alert("After", world.num_bodies + " bodies"); // 0 bodies
}
```
