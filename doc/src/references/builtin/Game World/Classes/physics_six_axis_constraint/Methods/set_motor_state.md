# set_motor_state
Set what the motor of an axis does.

`void physics_six_axis_constraint::set_motor_state(physics_constraint_axis axis, physics_motor_state state);`

## Arguments:
* physics_constraint_axis axis: the axis, see the `physics_constraint_axis` enum.
* physics_motor_state state: what the motor should do, see the `physics_motor_state` enum. The default is PHYSICS_MOTOR_OFF.

## Remarks:
Each axis has its own motor. Their targets are set for all axes together, with `target_position` and `target_velocity` for the translations, and `target_rotation` and `target_angular_velocity` for the rotations. A motor has no effect on an axis that is fixed. An exception is thrown if the axis or state is not valid.

## Example:
```NVGT
void main() {
	physics_world world;
	// A crane that holds a crate of a ton, and moves it to the side and up.
	physics_body_id crate = world.create_and_add_body(physics_box_shape_create(vector(0.5, 0.5, 0.5)), vector(0, 0, 3), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	physics_six_axis_constraint@ crane = world.create_six_axis_constraint(physics_body_id(), crate, vector(0, 0, 3));
	crane.set_limits(PHYSICS_AXIS_TRANSLATION_X, -5, 5);
	crane.set_limits(PHYSICS_AXIS_TRANSLATION_Z, -2.5, 2);
	crane.target_velocity = vector(1, 0, 0.5);
	crane.set_motor_state(PHYSICS_AXIS_TRANSLATION_X, PHYSICS_MOTOR_VELOCITY);
	crane.set_motor_state(PHYSICS_AXIS_TRANSLATION_Z, PHYSICS_MOTOR_VELOCITY);
	for (int i = 0; i < 120; i++) world.update(1.0 / 60);
	alert("Crane", "The crate moved " + round(crane.position.x, 1) + " meters to the right and " + round(crane.position.z, 1) + " up."); // 2 and 1
}
```