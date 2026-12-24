# sound_is_playing
Determine whether a sound is playing right now.

`bool sound_pool::sound_is_playing(int slot);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.

## Returns:
bool: true if the sound is playing, false if it is paused, has finished or is out of range, or if the slot is not in use.
