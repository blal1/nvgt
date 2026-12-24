# ground_state
What the character is standing on, if anything.

`const physics_ground_state physics_character::ground_state;`

## Remarks:
See the `physics_ground_state` enum. This is updated by `physics_world::update()`.

## Example:
```NVGT
void main() {
	physics_world world;
	world.create_and_add_body(physics_box_shape_create(vector(10, 10, 0.5)), vector(0, 0, -0.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	physics_character player(world, 1.8, 0.3, vector(0, 0, 3));
	int steps = 0;
	do {
		world.update(1.0 / 60);
		steps++;
	} while (player.ground_state != PHYSICS_GROUND_STATE_ON_GROUND and steps < 600);
	alert("Landed", "After " + round(steps / 60.0, 1) + " seconds"); // 0.8
}
```
