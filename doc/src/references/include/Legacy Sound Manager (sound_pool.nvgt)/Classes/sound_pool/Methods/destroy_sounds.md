# destroy_sounds
Destroy every sound that belongs to an owner.

`bool sound_pool::destroy_sounds(string owner);`

## Arguments:
* string owner: the owner, as set with `set_sound_owner()`.

## Returns:
bool: always true, even if no sound belongs to the owner.

## Remarks:
All sounds whose owner begins with the given text are destroyed, see `set_sound_owner()`. An empty string matches every sound.
