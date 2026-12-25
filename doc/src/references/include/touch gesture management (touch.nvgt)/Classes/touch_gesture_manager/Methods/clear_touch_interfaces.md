# clear_touch_interfaces
Removes all the interfaces from the manager.

`void touch_gesture_manager::clear_touch_interfaces();`

## Remarks:
No gestures are handled until you add another interface.

This can be done while fingers are on the screen, for example when a gesture opens a menu. An interface that is removed gets no more gestures from them, but its `on_released_finger` method is still called at their next event, so a `touch_keyboard_interface` releases its keys. For this, the manager's `monitor` method must still be called. To release the keys at once, call the `force_release_all` method of the interface.
