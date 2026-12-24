# clear_touch_interfaces
Removes all the interfaces from the manager.

`void touch_gesture_manager::clear_touch_interfaces();`

## Remarks:
No gestures are handled until you add another interface.

Do this while no finger is on the screen. An interface that is removed isn't told that a finger has been lifted, so a key simulated by a `touch_keyboard_interface` would stay down. Call its `force_release_all` method if you can't be sure.
