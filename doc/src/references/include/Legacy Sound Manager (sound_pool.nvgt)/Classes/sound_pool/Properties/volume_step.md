# volume_step
How quickly sounds become quieter with distance. The default is 1.

`float sound_pool::volume_step;`

## Remarks:
This is passed to the sound engine as the `rolloff` of each sound. Higher values make sounds fade over a shorter distance, and 0 means that distance does not affect the volume. With the standard attenuators, a sound loses about 1.75 decibels for each unit of distance at the default of 1, see `mixer::rolloff`. In BGT this was a number of decibels for each tile, so you may need to adjust values from BGT games by ear.

For orientation, these are the losses for a sound straight ahead without HRTF:
* At 1: 16 decibels at 10 tiles, 35 at 20 and 77 at 40, which is silence.
* At 0.5: 8 decibels at 10 tiles and 18 at 20.

Whatever the volume step, a sound becomes silent at a distance of 50 units, because that is the `max_distance` of every sound object. To let one carry further, raise it after playing the sound, as in `pool.items[slot].handle.max_distance = 200;`. If the pool has a `max_distance` of its own, a looping sound that has been out of range and is loaded again returns to 50.

If the rooms of your game are small and their sounds hard to tell apart, a value of 2 makes the nearest one stand out. On a large map, values below 1 let the player hear landmarks from afar.

A sound keeps the value that this property had when it was played. Use `update_sound_positioning_values()` to change it afterwards.
