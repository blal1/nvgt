# min_distance
The distance from the listener within which the mixer is at full volume.

`float mixer::min_distance;`

## Remarks:
The default is 1. Beyond this the volume falls according to `rolloff`.

On a sound that has nothing loaded, this is always 1.
