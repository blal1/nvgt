# play_stationary
Play a sound that has no position, such as a menu click, the player's own footsteps or background music.

1. `int sound_pool::play_stationary(string filename, bool looping, bool persistent = false);`
2. `int sound_pool::play_stationary(string filename, pack_interface@ packfile, bool looping, bool persistent = false);`

## Arguments:
* string filename: the sound to play.
* pack_interface@ packfile: the pack to load the sound from. Leave it out or pass null to use the `pack_file` property of the pool.
* bool looping: whether the sound should repeat until it is destroyed.
* bool persistent = false: whether the slot stays reserved after the sound has finished, until you call `destroy_sound()`.

## Returns:
int: the slot of the sound, or -1 if the sound could not be loaded or no slot is free.

## Remarks:
Moving the listener has no effect on a stationary sound, and neither do the update_sound methods that change a position or range. `max_distance` does not apply to it.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Press space to shoot");
	sound_pool pool;
	pool.play_stationary("music.ogg", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) pool.play_stationary("shot.ogg", false); // Several shots can overlap.
	}
}
```
