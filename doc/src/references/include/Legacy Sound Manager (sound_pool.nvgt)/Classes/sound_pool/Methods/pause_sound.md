# pause_sound
Pause a sound.

`bool sound_pool::pause_sound(int slot);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.

## Returns:
bool: true if the sound was paused, false if the slot is not in use, the sound has finished or it is already paused.

## Remarks:
Use `resume_sound()` to continue the sound. A paused sound keeps its slot until it is destroyed, or until it has been resumed and finishes.
