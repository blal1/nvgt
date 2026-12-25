# set_limits
Set how far the bodies can move along an axis or turn around it.

`void physics_six_axis_constraint::set_limits(physics_constraint_axis axis, float min_limit, float max_limit);`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum.
* float min_limit: the lowest position in meters, or the lowest angle in radians, from -pi to 0.
* float max_limit: the highest position in meters, or the highest angle in radians, from 0 to pi.

## Remarks:
Two equal limits fix the axis at that position. Bodies that are outside of the new limits are moved back into them. Angles closer than half a degree to 0 or pi are treated as 0 or pi. An exception is thrown if the axis is not valid, if a limit is out of range or if the minimum is greater than the maximum.

## Example:
```NVGT
void main() {
	physics_world world;
	// A drawer that can be pulled out by half a meter.
	physics_body_id drawer = world.create_and_add_body(physics_box_shape_create(vector(0.2, 0.2, 0.1)), vector(0, 0, 1), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	physics_six_axis_constraint@ rails = world.create_six_axis_constraint(physics_body_id(), drawer, vector(0, 0, 1));
	rails.set_limits(PHYSICS_AXIS_TRANSLATION_Y, 0, 0.5);
	world.set_linear_velocity(drawer, vector(0, 1, 0));
	for (int i = 0; i < 60; i++) world.update(1.0 / 60);
	alert("Drawer", "It is open by " + round(rails.position.y, 1) + " meters."); // 0.5
}
```