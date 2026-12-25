# physics_constraint
A connection between two bodies of a physics_world, or between a body and the world itself, that limits how they can move.

There is a class for each kind of constraint, derived from physics_constraint, so that all of them have the properties and methods listed here:
* physics_fixed_constraint: holds two bodies together as if they were glued.
* physics_point_constraint: holds them together at one point, around which they turn freely, like the links of a chain.
* physics_hinge_constraint: lets them turn around one axis only, like a door or a wheel.
* physics_slider_constraint: lets them move along one axis only, like a lift or a drawer.
* physics_distance_constraint: keeps two points within a range of distances, like a rope, a rod or a spring.
* physics_cone_constraint: holds them together at one point and limits how far they tilt, like a shoulder.
* physics_pulley_constraint: connects them with a rope over two wheels, like the buckets of a well.
* physics_six_axis_constraint: lets you choose how they can move along and around each axis.

They are created with methods of the world, such as `physics_world::create_hinge_constraint()`. Handles can be cast, `cast<physics_hinge_constraint>(constraint)` returning null if the constraint is of a different kind.

## Remarks:
Give an invalid id, `physics_body_id()`, in place of one of the two bodies to attach the other to a fixed place in the world.

The world keeps its constraints, so you only need to keep a handle if you want to change or remove one later. A constraint is removed when you call `remove()`, when it breaks, when one of its bodies is removed or destroyed, and when the world is destroyed. After that its handles can still be used safely: `is_valid` is false, properties are 0, false or invalid, and changes do nothing.

Two bodies with a constraint between them don't collide with each other, so that a door doesn't get caught on its frame. Set `collide_connected` to change this.

A constraint can be made to break under too much force with `break_force` and `break_torque`.

Changes of a constraint wake up its bodies. Values that are not valid numbers cause an exception.

## Example:
```NVGT
void main() {
	physics_world world;
	// A lamp of about 4 kilograms that hangs from the ceiling, 1 meter below the point it is attached to.
	physics_body_id lamp = world.create_and_add_body(physics_sphere_shape_create(0.1), vector(0, 0, 2), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	physics_constraint@ cable = world.create_point_constraint(physics_body_id(), lamp, vector(0, 0, 3));
	world.set_linear_velocity(lamp, vector(1, 0, 0)); // Somebody bumps into it.
	float farthest = 0;
	for (int i = 0; i < 120; i++) {
		world.update(1.0 / 60);
		farthest = fmax(farthest, world.get_position(lamp).x);
	}
	alert("Lamp", "It swings " + round(farthest, 2) + " meters to the side.");
	cable.remove();
	for (int i = 0; i < 30; i++) world.update(1.0 / 60);
	alert("Lamp", "Without its cable it fell to " + round(world.get_position(lamp).z, 1));
}
```