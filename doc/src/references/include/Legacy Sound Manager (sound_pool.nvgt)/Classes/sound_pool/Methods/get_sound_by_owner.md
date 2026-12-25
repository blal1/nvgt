# get_sound_by_owner
Find a sound that belongs to an owner.

`int sound_pool::get_sound_by_owner(string owner, int priority = 0);`

## Arguments:
* string owner: the owner, as set with `set_sound_owner()`.
* int priority = 0: the priority that the sound was given.

## Returns:
int: the first slot whose owner begins with the given text and whose priority is the same, or -1 if there is none.

This saves you from keeping slot numbers in the objects of your game. An owner disappears from the pool along with its sound, so a result of -1 can also mean that the sound has finished.

## Example:
```NVGT
#include "sound_pool.nvgt"

const int engine_sound = 0, horn_sound = 1; // The priorities tell the two sounds of the car apart.

void main() {
	show_window("Press space to rev up the engine");
	sound_pool pool;
	pool.set_sound_owner(pool.play_2d("engine.ogg", 0, 0, 5, 0, true), "car.", engine_sound);
	pool.set_sound_owner(pool.play_2d("horn.ogg", 0, 0, 5, 0, true), "car.", horn_sound);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (!key_pressed(KEY_SPACE)) continue;
		int slot = pool.get_sound_by_owner("car.", engine_sound);
		if (slot > -1) pool.update_sound_start_values(slot, 0, 0, 140);
	}
}
```
