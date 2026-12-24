# resume_sound
Continue a sound that was paused with `pause_sound()`.

`bool sound_pool::resume_sound(int slot);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.

## Returns:
bool: true if the slot is in use and was paused, false otherwise.

## Remarks:
This currently only restarts looping sounds. For a sound that does not loop, the method returns true but the sound stays silent. If you need to pause such sounds, play them with a sound object of your own.

If the listener has moved out of range since the sound was paused, the sound starts when the listener comes back.
