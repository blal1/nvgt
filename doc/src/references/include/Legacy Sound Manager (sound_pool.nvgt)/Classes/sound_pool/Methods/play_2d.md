# play_2d
Play a sound in 2 dimensions.

1. `int sound_pool::play_2d(string filename, pack_interface@ packfile, float listener_x, float listener_y, float sound_x, float sound_y, bool looping, bool persistent = false);`
2. `int sound_pool::play_2d(string filename, pack_interface@ packfile, float listener_x, float listener_y, float sound_x, float sound_y, double rotation, bool looping, bool persistent = false);`
3. `int sound_pool::play_2d(string filename, float listener_x, float listener_y, float sound_x, float sound_y, bool looping, bool persistent = false);`
4. `int sound_pool::play_2d(string filename, float listener_x, float listener_y, float sound_x, float sound_y, double rotation, bool looping, bool persistent = false);`

## Arguments:
* string filename: the sound to play.
* pack_interface@ packfile: the pack to load the sound from. Leave it out or pass null to use the `pack_file` property of the pool.
* float listener_x, listener_y: the position of the listener.
* float sound_x, sound_y: the position of the sound.
* double rotation: the direction the listener faces, in radians. Use `calculate_theta()` to convert from degrees. Without this argument the listener faces north.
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
	show_window("Dog");
	sound_pool pool;
	pool.max_distance = 30;
	// The dog is 5 tiles east of a listener who is facing east, so it is heard in front.
	int dog = pool.play_2d("bark.ogg", 0, 0, 5, 0, calculate_theta(90), false);
	if (dog == -1) alert("Error", "The sound could not be played.");
	else if (dog == -2) alert("Too far", "The dog is too far away to be heard.");
	else {
		while (pool.sound_is_playing(dog)) wait(5);
	}
}
```
