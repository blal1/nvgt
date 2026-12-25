# physics_cylinder_shape_create
Create a cylinder shape.

`physics_cylinder_shape@ physics_cylinder_shape_create(float half_height, float radius, float convex_radius = 0.05f, physics_material@ mat = null);`

## Arguments:
* float half_height: half of the height of the cylinder.
* float radius: the radius of the cylinder.
* float convex_radius = 0.05f: how much the edges are rounded, see `physics_box_shape_create()`.
* physics_material@ mat = null: the material of the shape, which gives bodies made from the shape their friction and restitution, and determines how it absorbs, scatters and lets through sound in acoustic simulations such as sound_environment, see `physics_material_get()`. If null, the default material is used.

## Returns:
physics_cylinder_shape@: the new shape, or null if it could not be created, such as when a size is negative. Cylinders with a size of 0 are accepted, but have no volume, so they can't be used for dynamic bodies. An exception is thrown if a size is not a number or infinite.

## Remarks:
Like a capsule, a cylinder stands along the y axis of the shape, so rotate its body to stand it up in a z up world. Cylinders suit barrels, pillars and wheels.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	physics_world world;
	world.create_and_add_body(physics_box_shape_create(vector(10, 10, 0.5)), vector(0, 0, -0.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	// A barrel, 1 meter tall and 60 centimeters wide, dropped upright from 2 meters.
	physics_cylinder_shape@ barrel_shape = physics_cylinder_shape_create(0.5, 0.3, 0.05, physics_material_get("wood"));
	physics_body_id barrel = world.create_and_add_body(barrel_shape, vector(0, 0, 2.5), quaternion_from_axis_angle(vector(1, 0, 0), 1.5707964), PHYSICS_BODY_DYNAMIC);
	for (int i = 0; i < 180; i++) world.update(1.0 / 60);
	alert("Barrel", "Its center is at a height of " + round(world.get_position(barrel).z, 1)); // 0.5
}
```
