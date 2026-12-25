# update_sound_1d
Move a sound in a world with 1 dimension.

`bool sound_pool::update_sound_1d(int slot, int x);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.
* int x: the new position of the sound.

## Returns:
bool: true if the sound was moved, false if the slot is not in use.

## Remarks:
The coordinates are integers, so fractions are dropped, even though the play methods accept them.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Rolling barrel");
	sound_pool pool;
	int barrel_x = 30;
	int barrel = pool.play_1d("barrel.ogg", 0, barrel_x, true);
	while (barrel_x > -30) {
		wait(150);
		barrel_x--;
		pool.update_sound_1d(barrel, barrel_x); // It rolls past the player from right to left.
	}
	pool.destroy_sound(barrel);
}
```
