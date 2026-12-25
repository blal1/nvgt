# destroy_sounds
Destroy every sound that belongs to an owner.

`bool sound_pool::destroy_sounds(string owner);`

## Arguments:
* string owner: the owner, as set with `set_sound_owner()`.

## Returns:
bool: always true, even if no sound belongs to the owner.

## Remarks:
All sounds whose owner begins with the given text are destroyed, see `set_sound_owner()`. An empty string matches every sound.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Press space to defeat the first goblin");
	sound_pool pool;
	for (int i = 1; i <= 3; i++) {
		int slot = pool.play_2d("goblin.ogg", 0, 0, i * 4, 5, true);
		pool.set_sound_owner(slot, "goblin." + i + ".");
	}
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) pool.destroy_sounds("goblin.1."); // "goblin." would silence all of them.
	}
}
```
