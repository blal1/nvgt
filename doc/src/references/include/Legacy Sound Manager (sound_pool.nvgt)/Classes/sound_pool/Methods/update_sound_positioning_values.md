# update_sound_positioning_values
Give one sound its own pan step and volume step.

`bool sound_pool::update_sound_positioning_values(int slot, float pan_step = -1, float volume_step = -1, bool update_sound = true);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.
* float pan_step = -1: the new pan step. A negative value means the `pan_step` property of the pool.
* float volume_step = -1: the new volume step. A negative value means the `volume_step` property of the pool.
* bool update_sound = true: whether to reposition the sound now. If false, the new values are used the next time the listener or the sound is updated.

## Returns:
bool: true if the values were changed, false if the slot is not in use.

## Remarks:
Use this to make something audible over a longer or shorter distance than the rest of the map. For example, a volume step below that of the pool makes a sound fade less with distance.

If the pool has a `max_distance`, it applies to this sound as well, whatever its volume step. In addition, a sound is silent from a distance of 50 units on, see `volume_step`.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Lighthouse");
	sound_pool pool;
	int y = 0;
	int horn = pool.play_2d("foghorn.ogg", 0, y, 0, 40, true);
	pool.update_sound_positioning_values(horn, -1, 0.3); // Audible from far away.
	pool.play_2d("seagull.ogg", 0, y, 5, 10, true); // This one fades as usual.
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_UP)) y++;
		if (key_pressed(KEY_DOWN)) y--;
		pool.update_listener_2d(0, y);
	}
}
```
