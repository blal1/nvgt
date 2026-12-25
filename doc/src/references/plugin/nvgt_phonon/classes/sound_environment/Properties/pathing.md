# pathing
Whether sound is heard travelling around obstacles between the probes of the environment.

`bool pathing;`

## Remarks:
The default is false. Pathing needs paths to be baked, see `bake()`, and then lets a sound that is occluded by a wall still be heard coming from where it actually reaches the listener, such as through a doorway. It is heard in proportion to how occluded the direct sound is, and uses each source's `apply_occlusion` and `apply_pathing` properties.

Changing this rebuilds the environment's simulator the next time the simulation is idle and `update()` is called, so reflections briefly drop out until they have been simulated again. Avoid changing it every frame.

## Example:
```NVGT
#pragma plugin nvgt_phonon

void main() {
	physics_world world;
	// ... create level ...
	sound_environment env;
	env.set_raycaster(world);
	if (file_exists("level1.baked")) env.load_baked_data(file_get_contents("level1.baked"));
	else { // Slow, so a finished game should come with the file.
		env.generate_probes(vector(0, 0, 0), vector(50, 50, 5));
		env.bake();
	}
	env.pathing = env.has_baked_paths;
	// ... create sounds with env.new_mixer() and call env.update() in the game loop ...
}
```
