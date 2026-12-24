# play_3d
Play a sound in 3 dimensions.

1. `int sound_pool::play_3d(string filename, pack_interface@ packfile, float listener_x, float listener_y, float listener_z, float sound_x, float sound_y, float sound_z, double rotation, bool looping, bool persistent = false);`
2. `int sound_pool::play_3d(string filename, pack_interface@ packfile, vector listener, vector sound_coordinate, double rotation, bool looping, bool persistent = false);`
3. `int sound_pool::play_3d(string filename, float listener_x, float listener_y, float listener_z, float sound_x, float sound_y, float sound_z, double rotation, bool looping, bool persistent = false);`
4. `int sound_pool::play_3d(string filename, vector listener, vector sound_coordinate, double rotation, bool looping, bool persistent = false);`

## Arguments:
* string filename: the sound to play.
* pack_interface@ packfile: the pack to load the sound from. Leave it out or pass null to use the `pack_file` property of the pool.
* float listener_x, listener_y, listener_z: the position of the listener (1, 3).
* float sound_x, sound_y, sound_z: the position of the sound (1, 3).
* vector listener: the position of the listener (2, 4).
* vector sound_coordinate: the position of the sound (2, 4).
* double rotation: the direction the listener faces, in radians. Use `calculate_theta()` to convert from degrees.
* bool looping: whether the sound should repeat until it is destroyed.
* bool persistent = false: whether the slot stays reserved after the sound has finished, until you call `destroy_sound()`.

## Returns:
int: the slot of the sound, -1 if the sound could not be loaded or no slot is free, or -2 if the sound does not loop and is further away than `max_distance`.

## Remarks:
A looping sound that is too far away to be heard still gets a slot, and starts when the listener comes into range. See the introduction to this include for how long a slot number stays valid.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("3D Sound Demo");
	sound_pool pool;
	pool.max_distance = 60;
	vector me(0, 0, 0);
	double facing = 0; // Degrees.
	// A bird in a tree, 10 tiles east, 15 tiles north and 5 tiles up.
	pool.play_3d("bird.ogg", me, vector(10, 15, 5), calculate_theta(facing), true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) facing = turnleft(facing, 45);
		if (key_pressed(KEY_RIGHT)) facing = turnright(facing, 45);
		if (key_pressed(KEY_UP)) me = move(me.x, me.y, facing);
		if (key_pressed(KEY_PAGEUP)) me.z += 1;
		if (key_pressed(KEY_PAGEDOWN)) me.z -= 1;
		pool.update_listener_3d(me, calculate_theta(facing));
	}
}
```
