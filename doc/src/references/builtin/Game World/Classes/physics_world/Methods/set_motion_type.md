# set_motion_type
Change whether a body is static, kinematic or dynamic.

`void physics_world::set_motion_type(const physics_body_id&in id, physics_body_type type, physics_activation activation = PHYSICS_ACTIVATE);`

## Arguments:
* const physics_body_id&in id: the body to operate on, as returned by `create_and_add_body()`.
* physics_body_type type: the new motion type.
* physics_activation activation = PHYSICS_ACTIVATE: whether to wake the body up.

## Remarks:
Changing a body to static freezes it where it is, and changing it back to dynamic lets it fall again, which is how you could make an object pick up-able. Remember that static bodies should be in the non moving layer, so a body that will ever be moved should be created in the moving layer. This also works for a body that was created as static.

Nothing happens if the body's shape must be static, such as a plane, and the new type is PHYSICS_BODY_DYNAMIC, or the body was created as static with such a shape. An exception is thrown if the new type is PHYSICS_BODY_DYNAMIC and the shape has no valid mass, see `create_and_add_body()`.

## Example:
```NVGT
void main() {
	physics_world world;
	physics_body_id lamp = world.create_and_add_body(physics_sphere_shape_create(0.2), vector(0, 0, 5), IDENTITY_QUATERNION, PHYSICS_BODY_KINEMATIC);
	for (int i = 0; i < 60; i++) world.update(1.0 / 60);
	alert("Hanging", "Height " + round(world.get_position(lamp).z, 1)); // 5
	world.set_motion_type(lamp, PHYSICS_BODY_DYNAMIC); // The rope breaks.
	for (int i = 0; i < 60; i++) world.update(1.0 / 60);
	alert("Falling", "Height " + round(world.get_position(lamp).z, 1));
}
```
