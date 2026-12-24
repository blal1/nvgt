# set_max_linear_velocity
Limit how fast a body can move.

`void physics_world::set_max_linear_velocity(const physics_body_id&in id, float v);`

## Arguments:
* const physics_body_id&in id: the body to operate on, as returned by `create_and_add_body()`.
* float v: the speed limit in meters per second.

## Remarks:
A body that is going faster than this is slowed to the limit. Very fast bodies can pass through thin ones, so it can help to lower this.

## Example:
```NVGT
void main() {
	physics_world world;
	physics_body_id parachutist = world.create_and_add_body(physics_sphere_shape_create(0.5), vector(0, 0, 1000), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	world.set_max_linear_velocity(parachutist, 6); // Never faster than 6 meters per second.
	for (int i = 0; i < 300; i++) world.update(1.0 / 60);
	alert("After 5 seconds", "Falling at " + round(world.get_linear_velocity(parachutist).length(), 1) + " meters per second"); // 6
}
```
