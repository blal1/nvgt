# set_sound_object
Sets the sound object with which the menu plays its sound files.

`bool dynamic_menu::set_sound_object(sound@ handle);`

## Arguments:
* sound@ handle: the sound to use, or null to let the menu create its own.

## Returns:
bool: true on success, false if the menu is running.

## Remarks:
Use this if you want access to the sound that plays the items, for example to change its volume in the callback. The menu loads files into this object, so don't use it for anything else in the meantime.
