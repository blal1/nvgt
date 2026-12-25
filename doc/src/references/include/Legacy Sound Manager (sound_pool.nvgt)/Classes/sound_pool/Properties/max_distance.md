# max_distance
The distance at which sounds can no longer be heard. The default is 0, which means that there is no limit.

`int sound_pool::max_distance;`

## Remarks:
Looping sounds further away than this are closed, and are loaded again when the listener comes back into range. They then start from the beginning, or from the offset passed to the play method, instead of continuing where they were. On a map with many looping sounds this saves memory and processing time.

`play_2d()` and `play_3d()` return -2 instead of playing a non-looping sound that is out of range. A non-looping sound that is already playing is not stopped when the listener moves away.

The distance is the sum of the distances on each axis, not a straight line. A sound 3 tiles east and 4 tiles north is 7 tiles away. If the sound has a range, the distance to the nearest edge of its area counts.

With the default `volume_step` of 1, a sound is 35 decibels quieter at 20 tiles and practically silent at 40, so a value from 30 to 40 cuts nothing off that could be heard. At 50 tiles in a straight line, every sound is silent, even with a lower volume step or without a limit here. See `volume_step` for how to change that.

Stationary sounds are never closed.

See `sound_is_active()` for an example.
