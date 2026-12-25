# set_limits
Set how far the hinge can turn.

`void physics_hinge_constraint::set_limits(float min_limit, float max_limit);`

## Arguments:
* float min_limit: the lowest angle in radians, from -pi to 0.
* float max_limit: the highest angle in radians, from 0 to pi.

## Remarks:
Limits of 0 and 0 lock the hinge, such as for a door that is locked. A hinge that is outside of its new limits is moved back into them. Limits from -pi to pi allow full turns. An exception is thrown if a limit is out of range.

## Example:
```NVGT
void main() {
	physics_world world;
	physics_body_id door = world.create_and_add_body(physics_box_shape_create(vector(0.5, 0.05, 1)), vector(0.5, 0, 1), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	physics_hinge_constraint@ hinge = world.create_hinge_constraint(physics_body_id(), door, vector(0, 0, 1), vector(0, 0, 1), 0, 0); // Locked.
	string result;
	for (int attempt = 0; attempt < 2; attempt++) {
		world.add_angular_impulse(door, vector(0, 0, 50));
		for (int i = 0; i < 60; i++) world.update(1.0 / 60);
		result += "Angle: " + round(hinge.angle, 1) + "\n";
		hinge.set_limits(0, 1.5); // Unlock it.
	}
	alert("Door", result);
}
```