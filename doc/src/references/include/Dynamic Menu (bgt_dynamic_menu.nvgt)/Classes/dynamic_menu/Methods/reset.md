# reset
Removes all the items, and optionally restores the default settings.

`bool dynamic_menu::reset(bool completely);`

## Arguments:
* bool completely: if this is true, the settings are reset too. If it's false, only the items are removed.

## Returns:
bool: true on success, false if the menu is running.

## Remarks:
A complete reset sets `wrap` and `allow_escape` to true, `enable_home_and_end` to false and the speech mode to 0, and forgets the voice, sound object, callback and joystick.
