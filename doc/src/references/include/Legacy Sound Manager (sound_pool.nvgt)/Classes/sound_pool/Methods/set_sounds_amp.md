# set_sounds_amp
Change the volume of the sounds of an owner, without changing the volume that was set when they were played.

`bool sound_pool::set_sounds_amp(string owner, int priority, float amp);`

## Arguments:
* string owner: the owner, as set with `set_sound_owner()`.
* int priority: only sounds with this priority are changed.
* float amp: the volume, from -100 (silent) to 0 (no change).

## Returns:
bool: always true, even if no sound matches.

## Remarks:
All sounds whose owner begins with the given text are changed. This uses the fade volume of the sounds, which is applied in addition to their normal volume. In legacy_sound_pool.nvgt the amp argument has a different scale, where 1 means no change.
