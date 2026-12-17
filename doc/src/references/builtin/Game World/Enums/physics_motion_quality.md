# physics_motion_quality
The quality of motion simulation for a body.

* PHYSICS_MOTION_QUALITY_DISCRETE: discrete collision detection; faster but fast-moving objects can pass through thin walls.
* PHYSICS_MOTION_QUALITY_LINEAR_CAST: continuous collision detection using linear casting; prevents tunneling but is more expensive.

## Remarks:
Discrete motion is suitable for most objects. Use linear cast motion quality for fast-moving objects like bullets or small debris that might otherwise pass through walls.
