# physics_tapered_cylinder_shape_create
Create a cylinder shape whose two ends have different radii, a cone with the top cut off when one is small.

`physics_tapered_cylinder_shape@ physics_tapered_cylinder_shape_create(float half_height, float top_radius, float bottom_radius, float convex_radius = 0.05f, physics_material@ mat = null);`

## Arguments:
* float half_height: half of the height of the shape.
* float top_radius: the radius of the flat end at the top (the positive y axis of the shape).
* float bottom_radius: the radius of the flat end at the bottom.
* float convex_radius = 0.05f: how much the edges are rounded, see `physics_box_shape_create()`. If it is larger than the smaller radius or half_height, it is lowered to that.
* physics_material@ mat = null: the material of the shape, see `physics_material_get()`. If null, the default material is used.

## Returns:
physics_tapered_cylinder_shape@: the new shape, or null if it could not be created, such as when half_height is not positive, a radius is negative or both radii are equal. For equal radii, use `physics_cylinder_shape_create()`. An exception is thrown if a size is not a number or infinite.

## Remarks:
Like a cylinder, it stands along the y axis of the shape. Use it for shapes such as buckets, lamp shades and traffic cones.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	// A traffic cone, 70 centimeters tall.
	physics_tapered_cylinder_shape@ cone = physics_tapered_cylinder_shape_create(0.35, 0.03, 0.2, 0.01);
	if (cone is null) return;
	cone.density = 100;
	alert("Cone", "Top radius " + round(cone.top_radius, 2) + ", bottom radius " + round(cone.bottom_radius, 2) + ", mass " + round(cone.mass, 1));
}
```
