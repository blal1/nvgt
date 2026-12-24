# volume_step
How quickly sounds become quieter with distance. The default is 1.

`float sound_pool::volume_step;`

## Remarks:
This is passed to the sound engine as the `rolloff` of each sound. Higher values make sounds fade over a shorter distance, and 0 means that distance does not affect the volume. With the standard attenuators, a sound loses about 1.75 decibels for each unit of distance at the default of 1, see `mixer::rolloff`. In BGT this was a number of decibels for each tile, so you may need to adjust values from BGT games by ear.

A sound keeps the value that this property had when it was played. Use `update_sound_positioning_values()` to change it afterwards.
