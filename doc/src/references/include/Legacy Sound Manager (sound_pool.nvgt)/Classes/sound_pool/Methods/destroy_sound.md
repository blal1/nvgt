# destroy_sound
Stop a sound and free its slot.

`bool sound_pool::destroy_sound(int slot);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.

## Returns:
bool: true if the sound was destroyed, false if the slot is not in use.

## Remarks:
This is needed for looping and persistent sounds. Other sounds free their slot when they finish.
