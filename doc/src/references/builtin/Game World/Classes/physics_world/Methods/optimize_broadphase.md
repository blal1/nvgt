# optimize_broadphase
Rebuild the structure the world uses to find nearby bodies so that it is as quick as possible.

`void physics_world::optimize_broadphase();`

## Remarks:
Call this once after adding a large number of bodies at the start of a level, for example every piece of static scenery, and before the first call to `update()`. There is no need to call it while the game runs.

## Example:
```NVGT
void main() {
	physics_world world(5000);
	physics_shape@ wall = physics_box_shape_create(vector(0.5, 0.5, 1));
	for (int i = 0; i < 2000; i++) world.create_and_add_body(wall, vector(i % 50, i / 50, 0), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	world.optimize_broadphase(); // Once, after the level has been loaded.
	alert("Level", world.num_bodies + " walls are ready."); // 2000
}
```
