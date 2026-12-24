# add_angular_impulse
Give a body a sudden spin.

`void physics_world::add_angular_impulse(const physics_body_id&in id, const vector&in impulse);`

## Arguments:
* const physics_body_id&in id: the body to operate on, as returned by `create_and_add_body()`.
* const vector&in impulse: the angular impulse, whose direction is the axis the body starts to turn around.

## Remarks:
This changes the body's angular velocity immediately and once.

## Example:
```NVGT
void main() {
	physics_world world;
	world.gravity = vector(0, 0, 0);
	physics_body_id ball = world.create_and_add_body(physics_sphere_shape_create(0.5), vector(0, 0, 0), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	world.add_angular_impulse(ball, vector(0, 0, 100)); // Around the vertical axis.
	alert("Spin", round(world.get_angular_velocity(ball).z, 2) + " radians per second"); // At once, before any update.
}
```
