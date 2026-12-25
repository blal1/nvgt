# destroy_sound
Stop a sound and free its slot.

`bool sound_pool::destroy_sound(int slot);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.

## Returns:
bool: true if the sound was destroyed, false if the slot is not in use.

## Remarks:
This is needed for looping and persistent sounds. Other sounds free their slot when they finish.

After this, set the variable in which you kept the number to -1. All methods accept -1 and simply return false for it, whereas the old number may soon belong to another sound.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Press space to defuse the bomb");
	sound_pool pool;
	int ticking = pool.play_2d("ticking.ogg", 0, 0, 3, 2, true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE) and pool.destroy_sound(ticking)) {
			ticking = -1; // The number must not be used again.
			pool.play_2d("click.ogg", 0, 0, 3, 2, false);
		}
	}
}
```
