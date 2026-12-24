# max_distance
The distance at which sounds can no longer be heard. The default is 0, which means that there is no limit.

`int sound_pool::max_distance;`

## Remarks:
Looping sounds further away than this are closed, and are loaded again when the listener comes back into range. They then start from the beginning, or from the offset passed to the play method, instead of continuing where they were. On a map with many looping sounds this saves memory and processing time.

`play_2d()` and `play_3d()` return -2 instead of playing a non-looping sound that is out of range. A non-looping sound that is already playing is not stopped when the listener moves away.

The distance is the sum of the distances on each axis, not a straight line. A sound 3 tiles east and 4 tiles north is 7 tiles away.
