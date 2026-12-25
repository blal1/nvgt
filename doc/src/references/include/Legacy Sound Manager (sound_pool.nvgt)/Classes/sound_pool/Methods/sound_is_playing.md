# sound_is_playing
Determine whether a sound is playing right now.

`bool sound_pool::sound_is_playing(int slot);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.

## Returns:
bool: true if the sound is playing, false if it is paused, has finished or is out of range, or if the slot is not in use.

## Remarks:
Use this to wait for the end of a sound that you started with the persistent argument. For a looping sound, the difference between this method and `sound_is_active()` tells you whether it is out of range or paused.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Intro");
	sound_pool pool;
	int intro = pool.play_stationary("intro.ogg", false, true); // Persistent, so that the number stays valid.
	while (pool.sound_is_playing(intro) and !key_pressed(KEY_RETURN)) wait(5);
	pool.destroy_sound(intro); // Frees the slot, and stops the sound if enter was pressed.
}
```
