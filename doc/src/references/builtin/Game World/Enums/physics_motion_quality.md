# physics_motion_quality
The quality of motion simulation for a body.

* PHYSICS_MOTION_QUALITY_DISCRETE: the body is checked for collisions at its new position after each step. Fast objects can pass through thin walls.
* PHYSICS_MOTION_QUALITY_LINEAR_CAST: the whole way the body moves in a step is checked, so it can't pass through walls. This takes more work.

## Remarks:
No function takes these values at present, and all bodies use the discrete quality. To stop fast objects from passing through walls, make the walls thicker, pass a higher number of collision steps to `physics_world::update()`, or use `physics_world::cast_ray()` instead of a body for things like bullets.
