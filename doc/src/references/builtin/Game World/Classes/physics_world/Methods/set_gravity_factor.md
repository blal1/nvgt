# set_gravity_factor
Set how strongly gravity affects a body.

`void physics_world::set_gravity_factor(const physics_body_id&in id, float v);`

## Arguments:
* const physics_body_id&in id: the body to operate on, as returned by `create_and_add_body()`.
* float v: the factor the world's gravity is multiplied by for this body. 1 is normal, 0 makes the body float, and a negative value makes it fall upwards.

## Example:
```NVGT
void main() {
	physics_world world;
	physics_shape@ shape = physics_sphere_shape_create(0.2);
	physics_body_id stone = world.create_and_add_body(shape, vector(0, 0, 100), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	physics_body_id feather = world.create_and_add_body(shape, vector(5, 0, 100), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	world.set_gravity_factor(feather, 0.1); // A tenth of the normal gravity.
	for (int i = 0; i < 60; i++) world.update(1.0 / 60);
	alert("After a second", "The stone fell " + round(100 - world.get_position(stone).z, 1) + " meters, the feather " + round(100 - world.get_position(feather).z, 1));
}
```
