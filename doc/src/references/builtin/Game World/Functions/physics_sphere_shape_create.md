# physics_sphere_shape_create
Create a sphere shape.

`physics_sphere_shape@ physics_sphere_shape_create(float radius, physics_material@ mat = null);`

## Arguments:
* float radius: the radius of the sphere in meters.
* physics_material@ mat = null: the material of the shape, which gives bodies made from the shape their friction and restitution, and determines how it absorbs, scatters and lets through sound in acoustic simulations such as sound_environment, see `physics_material_get()`. If null, the default material is used.

## Returns:
physics_sphere_shape@: the new shape, or null if it could not be created, such as when the radius is not positive. An exception is thrown if it is not a number or infinite.

## Remarks:
A sphere is the cheapest shape to simulate and rolls realistically, which makes it good for balls, grenades and other small projectiles.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	physics_sphere_shape@ ball = physics_sphere_shape_create(0.11, physics_material_get("rubber"));
	ball.density = 80;
	alert("Ball", "Radius " + round(ball.radius, 2) + " meters, mass " + round(ball.mass, 2) + " kilograms"); // 0.11 meters, 0.45 kilograms
	if (physics_sphere_shape_create(-1) is null) alert("Ball", "A ball can't have a negative radius.");
}
```
