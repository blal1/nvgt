# update_sound_range_2d
Change the area that a sound covers in a world with 2 dimensions.

`bool sound_pool::update_sound_range_2d(int slot, int left_range, int right_range, int backward_range, int forward_range);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.
* int left_range, right_range, backward_range, forward_range: how many units the sound extends in each direction from its position.

## Returns:
bool: true if the range was changed, false if the slot is not in use.

## Remarks:
See `play_extended()` for what a range does. The ranges for the other directions are set to 0.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Spreading fire");
	sound_pool pool;
	int size = 0;
	int fire = pool.play_2d("fire.ogg", 0, 0, 10, 10, true);
	while (size < 12) {
		wait(500);
		size++;
		pool.update_sound_range_2d(fire, size, size, size, size);
	}
}
```
