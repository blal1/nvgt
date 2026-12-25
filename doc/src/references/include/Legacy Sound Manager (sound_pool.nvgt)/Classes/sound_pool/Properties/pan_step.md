# pan_step
How strongly the direction of a sound affects how it is heard. The default is 1.

`float sound_pool::pan_step;`

## Remarks:
This is passed to the sound engine as the `directional_attenuation_factor` of each sound. 0 means that direction has no effect. With HRTF, which is the default, 1 is already the full effect and higher values make no difference. Without HRTF, higher values make a sound at the side quieter still in the opposite ear. In BGT this was an amount of pan for each tile of distance, so values from BGT games do not carry over.

A sound keeps the value that this property had when it was played. Use `update_sound_positioning_values()` to change it afterwards.
