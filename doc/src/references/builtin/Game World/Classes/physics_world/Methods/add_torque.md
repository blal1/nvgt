# add_torque
Twist a body for the duration of the next update.

`void physics_world::add_torque(const physics_body_id&in id, const vector&in torque);`

## Arguments:
* const physics_body_id&in id: the body to operate on, as returned by `create_and_add_body()`.
* const vector&in torque: the torque in newton meters, whose direction is the axis to turn around.

## Remarks:
Like `add_force()`, a torque acts for a single update and is then forgotten, so apply it every frame to keep spinning something. For a sudden spin use `add_angular_impulse()`.

## Example:
```NVGT
void main() {
	physics_world world;
	world.gravity = vector(0, 0, 0);
	physics_body_id wheel = world.create_and_add_body(physics_cylinder_shape_create(0.1, 0.5), vector(0, 0, 0), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	for (int i = 0; i < 60; i++) {
		world.add_torque(wheel, vector(0, 20, 0)); // Again before every step, for as long as the motor runs.
		world.update(1.0 / 60);
	}
	alert("Wheel", "After a second it turns at " + round(world.get_angular_velocity(wheel).y, 1) + " radians per second");
}
```
