# set_touch_interfaces
Replaces the list of interfaces that receive gestures, or adds several to it.

`bool touch_gesture_manager::set_touch_interfaces(touch_interface@[] interfaces, bool append = false);`

## Arguments:
* touch_interface@[] interfaces: the interfaces.
* bool append = false: if this is true they are added to the existing ones, otherwise they replace them.

## Returns:
bool: true on success, false if `append` is true and the array is empty.

## Remarks:
The last interface of the array has the highest priority. See `add_touch_interface`.

This is the easiest way to change the controls between parts of a game, such as from a menu to the action. It can be done while fingers are on the screen, see `clear_touch_interfaces`. The new interfaces only get the fingers that land after the change.
