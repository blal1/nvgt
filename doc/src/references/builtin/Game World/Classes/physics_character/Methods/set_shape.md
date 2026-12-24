# set_shape
Change the character's shape, for example to crouch.

`bool physics_character::set_shape(physics_shape@ shape, float max_penetration_depth = FLOAT_MAX);`

## Arguments:
* physics_shape@ shape: the new shape.
* float max_penetration_depth = FLOAT_MAX: the most the new shape may overlap the world for the change to be allowed. By default there is no limit.

## Returns:
bool: true if the shape was changed, false if the new shape would overlap the world too much, such as when trying to stand up under a low ceiling, or if it is null or must be static, such as a plane.

## Example:
```NVGT
void main() {
	physics_world world;
	world.create_and_add_body(physics_box_shape_create(vector(10, 10, 0.5)), vector(0, 0, -0.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	physics_character player(world, 1.8, 0.3, vector(0, 0, 0));
	physics_shape@ standing = player.shape;
	physics_shape@ crouching = standing.scaled(vector(0.5, 0.5, 0.5));
	bool crouched = player.set_shape(crouching, 0.05);
	alert("Crouching", crouched);
	// False here would mean that there is no room to stand up.
	alert("Standing up", player.set_shape(standing, 0.05));
}
```
