# physics_material_create
Create a new physics material with specified physical properties.

`physics_material@ physics_material_create(float friction = 0.2f, float restitution = 0.0f, const string&in name = "");`

## Arguments:
* float friction = 0.2f: how much the surface grips things sliding on it, where 0 is perfectly slippery and 1 is very grippy.
* float restitution = 0.0f: how much of its speed a body keeps when bouncing off the surface, from 0 to 1.
* const string&in name = "": an optional name for the material.

## Returns:
physics_material@: the new material.

## Remarks:
This creates a new material with the specified friction and restitution. If the name matches an existing material, the new material copies that material's acoustic properties. Otherwise it starts with those of the generic material.

After creating a material, you can modify its properties and optionally register it with `physics_material_register()` to make it available by name.

## Example:
```NVGT
void main() {
	// Create a bouncy rubber material
	physics_material@ rubber = physics_material_create(0.9, 0.6, "my_rubber");
	// Drop a ball made of it onto a floor made of it, and find out how high it bounces.
	physics_world world;
	world.create_and_add_body(physics_box_shape_create(vector(5, 5, 0.5), 0.05, rubber), vector(0, 0, -0.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	physics_body_id ball = world.create_and_add_body(physics_sphere_shape_create(0.2, rubber), vector(0, 0, 3), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	float highest = 0;
	for (int i = 0; i < 120; i++) {
		world.update(1.0 / 60);
		if (world.get_linear_velocity(ball).z > 0) highest = fmax(highest, world.get_position(ball).z);
	}
	alert("Material", "The ball bounced up to " + round(highest, 1) + " meters.");
}
```
