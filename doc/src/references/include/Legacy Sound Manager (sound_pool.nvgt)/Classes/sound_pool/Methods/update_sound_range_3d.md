# update_sound_range_3d
Change the area that a sound covers in a world with 3 dimensions.

`bool sound_pool::update_sound_range_3d(int slot, int left_range, int right_range, int backward_range, int forward_range, int lower_range, int upper_range, bool update_sound = true);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.
* int left_range, right_range, backward_range, forward_range, lower_range, upper_range: how many units the sound extends in each direction from its position.
* bool update_sound = true: whether to reposition the sound now. If false, the new range is used the next time the listener or the sound is updated.

## Returns:
bool: true if the range was changed, false if the slot is not in use.

## Remarks:
See `play_extended()` for what a range does, and `update_sound_range_2d()` for an example.

If you want to change both the position and the range of a sound, pass false for update_sound here and then call `update_sound_3d()`. Otherwise the sound is heard at a wrong place for a moment.
