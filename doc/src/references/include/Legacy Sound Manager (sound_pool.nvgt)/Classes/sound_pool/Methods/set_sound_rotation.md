# set_sound_rotation, set_sounds_rotation
Store a rotation with one sound, or with all sounds of an owner.

1. `bool sound_pool::set_sound_rotation(int slot, double rotation, vector pivit);`
2. `bool sound_pool::set_sounds_rotation(string owner, double rotation, vector pivit);`

## Arguments:
* int slot: the slot of the sound (1).
* string owner: the beginning of the owner's name (2). Stationary sounds are skipped.
* double rotation: the rotation in radians.
* vector pivit: the point to rotate around.

## Returns:
bool: for the first method, false if the slot is not in use and true otherwise. The second always returns true.

## Remarks:
These methods only store the values. The current sound pool does not use them when it positions sounds, so they have no audible effect. To turn a group of sounds around a point, work out the new positions with the `rotate()` function and pass them to `update_sound_3d()`.
