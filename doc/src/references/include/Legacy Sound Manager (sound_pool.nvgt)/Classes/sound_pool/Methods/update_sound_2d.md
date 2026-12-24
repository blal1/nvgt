# update_sound_2d
Move a sound in a world with 2 dimensions.

`bool sound_pool::update_sound_2d(int slot, int x, int y);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.
* int x, y: the new position of the sound.

## Returns:
bool: true if the sound was moved, false if the slot is not in use.

## Remarks:
The coordinates are integers, so fractions are dropped, even though the play methods accept them.
