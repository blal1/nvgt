# resume_sound
Continue a sound that was paused with `pause_sound()`.

`bool sound_pool::resume_sound(int slot);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.

## Returns:
bool: true if the slot is in use and was paused, false otherwise.

## Remarks:
The sound continues from where it was paused.

If the listener has moved out of range since the sound was paused, the sound starts when the listener comes back.
