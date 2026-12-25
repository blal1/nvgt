# play_1d
Play a sound on a line, where it can only be to the left or right of the listener.

1. `int sound_pool::play_1d(string filename, pack_interface@ packfile, float listener_x, float sound_x, bool looping, bool persistent = false);`
2. `int sound_pool::play_1d(string filename, float listener_x, float sound_x, bool looping, bool persistent = false);`

## Arguments:
* string filename: the sound to play.
* pack_interface@ packfile: the pack to load the sound from. Leave it out or pass null to use the `pack_file` property of the pool.
* float listener_x: the position of the listener.
* float sound_x: the position of the sound.
* bool looping: whether the sound should repeat until it is destroyed.
* bool persistent = false: whether the slot stays reserved after the sound has finished, until you call `destroy_sound()`.

## Returns:
int: the slot of the sound, or -1 if the sound could not be loaded or no slot is free.

## Remarks:
Unlike `play_2d()` and `play_3d()`, this method never returns -2. A sound that does not loop is played even when it is further away than `max_distance`.

A looping sound that is too far away to be heard still gets a slot, and starts when the listener comes into range.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Corridor");
	sound_pool pool;
	int x = 0;
	int clock = pool.play_1d("clock.ogg", x, 12, true); // 12 tiles to the right.
	if (clock < 0) {
		alert("Error", "clock.ogg could not be played.");
		return;
	}
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) x--;
		if (key_pressed(KEY_RIGHT)) x++;
		pool.update_listener_1d(x);
	}
}
```
