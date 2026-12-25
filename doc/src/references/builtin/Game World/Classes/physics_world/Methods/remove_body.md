# remove_body
Take a body out of the simulation without destroying it.

`void physics_world::remove_body(const physics_body_id&in id);`

## Arguments:
* const physics_body_id&in id: the body to operate on, as returned by `create_and_add_body()`.

## Remarks:
A removed body can't collide or move, ignores forces and impulses, and is no longer found by `cast_ray()`, but it still exists and still counts as one of the world's maximum bodies until it is destroyed with `destroy_body()`. Its constraints are removed as well. In practice you will nearly always want `remove_and_destroy_body()`.

## Example:
```NVGT
void main() {
	physics_world world;
	physics_body_id crate = world.create_and_add_body(physics_box_shape_create(vector(0.5, 0.5, 0.5)), vector(0, 0, 0), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	world.remove_body(crate); // The player picks it up.
	alert("Carried", "In the world: " + world.is_added(crate)); // false
	world.destroy_body(crate); // There is no way to put it back, so destroy it and create a new one later.
}
```
