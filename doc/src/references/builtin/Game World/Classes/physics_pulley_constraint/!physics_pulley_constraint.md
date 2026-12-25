# physics_pulley_constraint
A constraint that connects two bodies with a rope that runs over two fixed points, so that one goes up when the other goes down, such as the buckets of a well or a lift with a counterweight. It is derived from physics_constraint and has all of its properties and methods, as well as those listed here. Create one with `physics_world::create_pulley_constraint()`.

## Remarks:
The property `force` of physics_constraint is the tension of the rope at the first body. At the second body it is multiplied by `ratio`. The property `torque` is always 0.