# set_sounds_amp
Change the volume of the sounds of an owner, without changing the volume that was set when they were played.

`bool sound_pool::set_sounds_amp(string owner, int priority, float amp);`

## Arguments:
* string owner: the owner, as set with `set_sound_owner()`.
* int priority: only sounds with this priority are changed.
* float amp: the amplitude that the sounds are multiplied with, from 0 (silent) to 1 (no change).

## Returns:
bool: always true, even if no sound matches.

## Remarks:
All sounds whose owner begins with the given text are changed. Sounds that are played later are not affected.

The amplitude is linear, so 0.5 makes a sound about 6 decibels quieter and 0.1 makes it 20 decibels quieter. It is applied in addition to the start volume of the sound and the effect of distance, and is kept until the sound is destroyed or you call this method again. Calling it repeatedly does not add up.

This uses the fade volume of the sounds, so it replaces any fade that you have set on them yourself. In legacy_sound_pool.nvgt the amp argument has a different scale, though 1 means no change there too.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Press space to open or close the door");
	sound_pool pool;
	bool closed = false;
	pool.set_sound_owner(pool.play_2d("rain.ogg", 0, 0, 0, 3, true), "outside.");
	pool.set_sound_owner(pool.play_2d("traffic.ogg", 0, 0, 5, 8, true), "outside.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (!key_pressed(KEY_SPACE)) continue;
		closed = !closed;
		pool.set_sounds_amp("outside.", 0, closed ? 0.2 : 1);
	}
}
```
