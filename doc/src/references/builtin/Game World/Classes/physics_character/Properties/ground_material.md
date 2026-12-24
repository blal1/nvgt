# ground_material
The material of the surface the character is standing on.

`const physics_material@ physics_character::ground_material;`

## Remarks:
This is null when the character is in the air or the shape underfoot has no material. It is what you would use to choose the sound of a footstep, for example by the material's `name`.

## Example:
```NVGT
void main() {
	physics_world world;
	physics_shape@ floor_shape = physics_box_shape_create(vector(10, 10, 0.5), 0.05, physics_material_get("gravel"));
	world.create_and_add_body(floor_shape, vector(0, 0, -0.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	physics_character player(world, 1.8, 0.3, vector(0, 0, 0));
	world.update(1.0 / 60);
	physics_material@ m = player.ground_material;
	if (m !is null) alert("Footstep", "Play the sounds in the folder steps/" + m.name); // steps/gravel
}
```
