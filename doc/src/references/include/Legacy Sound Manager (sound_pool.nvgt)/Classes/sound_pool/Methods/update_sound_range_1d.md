# update_sound_range_1d
Change the area that a sound covers in a world with 1 dimension.

`bool sound_pool::update_sound_range_1d(int slot, int left_range, int right_range);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.
* int left_range, right_range: how many units the sound extends to each side of its position.

## Returns:
bool: true if the range was changed, false if the slot is not in use.

## Remarks:
See `play_extended()` for what a range does. The ranges for the other directions are set to 0.
