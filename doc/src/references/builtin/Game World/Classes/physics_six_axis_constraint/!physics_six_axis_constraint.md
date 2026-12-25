# physics_six_axis_constraint
A constraint for which you choose how the bodies can move along each of three axes and turn around them, for anything that the other constraints can't do. Each of the six ways to move can be fixed, limited or free, and can have friction and a motor. It is derived from physics_constraint and has all of its properties and methods, as well as those listed here. Create one with `physics_world::create_six_axis_constraint()`.

## Remarks:
Most methods take an axis, a value of the `physics_constraint_axis` enum. For the three translations, limits are in meters and forces in newtons. For the three rotations, limits are in radians and forces are torques in newton meters.

At first every axis is fixed, so that the bodies are held together. Free or limit those that you need.

Positions, angles and targets are those of the second body as seen by the first, along the axes of the constraint. If the first body is the world and the axes were not changed, they are those of the world.