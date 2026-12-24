# add_touch_interface
Adds an interface to the list of those that receive gestures.

`bool touch_gesture_manager::add_touch_interface(touch_interface@ i);`

## Arguments:
* touch_interface@ i: the interface to add.

## Returns:
bool: true if the interface was added, false if it's null.

## Remarks:
The newest interface comes first. A gesture goes to the most recently added interface whose area contains the point where the finger was put down, and continues to older ones only if `allow_passthrough` is true for it.
