# pause_sound
Pause a sound.

`bool sound_pool::pause_sound(int slot);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.

## Returns:
bool: true if the sound was paused, false if the slot is not in use, the sound has finished or it is already paused.

## Remarks:
Continue the sound with `resume_sound()`. The slot of a paused sound that neither loops nor is persistent can be taken by the next sound that is played, in which case it can't be continued.
