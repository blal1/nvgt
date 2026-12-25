# hrtf
Whether new sounds are positioned with HRTF, which imitates how the ears hear direction and works best with headphones. The default is true.

`bool sound_pool::hrtf;`

## Remarks:
This is applied when a sound is played. Changing it does not affect sounds that are already in the pool.

Without HRTF, a sound to the side is only made quieter in the opposite ear, so sounds in front and behind are the same apart from `behind_pitch_decrease`. This suits loudspeakers and players who dislike the coloration of HRTF, so it is a good idea to offer the choice in the options of your game. To apply a new choice, destroy the sounds of the pool and play them again.
