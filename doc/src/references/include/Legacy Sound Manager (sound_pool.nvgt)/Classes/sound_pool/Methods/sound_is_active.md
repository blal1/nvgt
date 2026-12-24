# sound_is_active
Determine whether a sound is still in use.

`bool sound_pool::sound_is_active(int slot);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.

## Returns:
bool: true if the sound loops or is playing, false otherwise.

## Remarks:
A looping sound is active until it is destroyed, even when it is paused or too far away to be heard. A sound that does not loop is active only while it is playing, so this returns false once it has finished or been paused, including when it is persistent.
