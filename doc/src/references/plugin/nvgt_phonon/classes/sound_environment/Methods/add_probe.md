# add_probe
Add a single probe at a position.

`void sound_environment::add_probe(const vector&in position, float radius = 2);`

## Arguments:
* const vector&in position: the center of the probe.
* float radius = 2: the influence radius of the probe in meters, within which the listener is considered to be at the probe.

## Remarks:
Any baked data is discarded.

Use this instead of `generate_probes()` when you know the important places of a small level, or to add one in a spot that the automatic grid misses, such as a narrow doorway.

## Example:
```NVGT
#pragma plugin nvgt_phonon

void main() {
	physics_world world;
	// ... create two rooms with a door between them ...
	sound_environment env;
	env.set_raycaster(world);
	env.add_probe(vector(0, 0, 1.5), 4); // The middle of the first room.
	env.add_probe(vector(5, 0, 1.5), 1); // The doorway.
	env.add_probe(vector(10, 0, 1.5), 4); // The middle of the second room.
	if (env.bake()) file_put_contents("rooms.baked", env.save_baked_data());
}
```
