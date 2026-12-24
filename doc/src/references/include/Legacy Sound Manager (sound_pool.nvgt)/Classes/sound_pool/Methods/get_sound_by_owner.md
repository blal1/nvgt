# get_sound_by_owner
Find a sound that belongs to an owner.

`int sound_pool::get_sound_by_owner(string owner, int priority = 0);`

## Arguments:
* string owner: the owner, as set with `set_sound_owner()`.
* int priority = 0: the priority that the sound was given.

## Returns:
int: the first slot whose owner begins with the given text and whose priority is the same, or -1 if there is none.
