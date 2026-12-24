# set_position_and_rotation
Move and turn a body in one go.

`void physics_world::set_position_and_rotation(const physics_body_id&in id, const vector&in pos, const quaternion&in rot, physics_activation activation = PHYSICS_ACTIVATE);`

## Arguments:
* const physics_body_id&in id: the body to operate on, as returned by `create_and_add_body()`.
* const vector&in pos: the new position.
* const quaternion&in rot: the new rotation.
* physics_activation activation = PHYSICS_ACTIVATE: whether to wake the body up.

## Example:
```NVGT
void main() {
	physics_world world;
	physics_body_id player = world.create_and_add_body(physics_capsule_shape_create(0.6, 0.3), vector(0, 0, 1), IDENTITY_QUATERNION, PHYSICS_BODY_KINEMATIC);
	// Teleport the player to another room, facing the other way.
	world.set_position_and_rotation(player, vector(50, 20, 1), quaternion_from_axis_angle(vector(0, 0, 1), 3.14159));
	vector position = world.get_position(player);
	alert("Teleported", position.x + ", " + position.y); // 50, 20
}
```
