# update_sound_2d
Move a sound in a world with 2 dimensions.

`bool sound_pool::update_sound_2d(int slot, int x, int y);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.
* int x, y: the new position of the sound.

## Returns:
bool: true if the sound was moved, false if the slot is not in use.

## Remarks:
The coordinates are integers, so fractions are dropped, even though the play methods accept them.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Guard");
	sound_pool pool;
	int guard_x = -8, direction = 1;
	int guard = pool.play_2d("whistling.ogg", 0, 0, guard_x, 4, true);
	timer walk;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (walk.elapsed < 400) continue;
		walk.restart();
		guard_x += direction;
		if (abs(guard_x) >= 8) direction = -direction; // He walks to and fro in front of you.
		pool.update_sound_2d(guard, guard_x, 4);
	}
}
```
