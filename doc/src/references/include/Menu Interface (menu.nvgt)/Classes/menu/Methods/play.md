# play
Plays a sound in the same way as the menu plays its own sounds.

`bool menu::play(const string&in soundpath);`

## Arguments:
* const string&in soundpath: the name of the sound, without the `sounds_prefix` and `sounds_suffix`, which are added to it. The sound is looked for in `pack_file` if that is set.

## Returns:
bool: true if the sound started to play, false if it couldn't be loaded or the name is empty.
