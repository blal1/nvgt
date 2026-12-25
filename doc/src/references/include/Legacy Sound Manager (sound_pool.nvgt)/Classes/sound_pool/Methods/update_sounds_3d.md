# update_sounds_3d
Move every sound that belongs to an owner to the same position.

1. `bool sound_pool::update_sounds_3d(string owner, int x, int y, int z, double rotation = -1);`
2. `bool sound_pool::update_sounds_3d(string owner, vector coordinate, double rotation = -1);`

## Arguments:
* string owner: the owner, as set with `set_sound_owner()`.
* int x, y, z: the new position (1).
* vector coordinate: the new position (2). Fractions are dropped.
* double rotation = -1: a rotation in degrees to store with the sounds. This currently has no audible effect.

## Returns:
bool: always true, even if no sound belongs to the owner.

## Remarks:
All sounds whose owner begins with the given text are moved. Stationary sounds are skipped.

See `set_sound_owner()` for an example.
