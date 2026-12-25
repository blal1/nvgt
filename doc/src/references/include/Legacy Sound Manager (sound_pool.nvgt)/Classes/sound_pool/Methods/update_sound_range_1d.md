# update_sound_range_1d
Change the area that a sound covers in a world with 1 dimension.

`bool sound_pool::update_sound_range_1d(int slot, int left_range, int right_range);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.
* int left_range, right_range: how many units the sound extends to each side of its position.

## Returns:
bool: true if the range was changed, false if the slot is not in use.

## Remarks:
See `play_extended()` for what a range does. The ranges for the other directions are set to 0.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("The flood is coming");
	sound_pool pool;
	int width = 0;
	int water = pool.play_1d("water.ogg", 0, 20, true);
	while (width < 20) {
		wait(500);
		width++;
		pool.update_sound_range_1d(water, width, width); // It reaches the player in the end.
	}
	wait(2000);
}
```
