# current_fade_volume
The volume that a fade started with `set_fade()` has currently reached.

`const float mixer::current_fade_volume;`

## Remarks:
In the default engine this is in decibels, where 0 is full volume, and in an engine you create it is a linear gain, where 1 is full volume. These are also the values when no fade has been set. Audio is processed in small blocks, so right after `set_fade()` this can still be the previous value.

On a sound that has nothing loaded, this is always full volume.
