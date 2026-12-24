# update_sound_3d
Move a sound in a world with 3 dimensions.

1. `bool sound_pool::update_sound_3d(int slot, int x, int y, int z);`
2. `bool sound_pool::update_sound_3d(int slot, vector coordinate);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.
* int x, y, z: the new position of the sound (1).
* vector coordinate: the new position of the sound (2).

## Returns:
bool: true if the sound was moved, false if the slot is not in use.

## Remarks:
The position is stored as integers, so fractions are dropped, including those of a vector.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Passing car");
	sound_pool pool;
	pool.max_distance = 40;
	int x = -30;
	int car = pool.play_3d("engine.ogg", vector(0, 0, 0), vector(x, 5, 0), 0, true);
	while (x < 30) {
		wait(100);
		x += 1;
		pool.update_sound_3d(car, x, 5, 0);
	}
	pool.destroy_sound(car);
}
```
