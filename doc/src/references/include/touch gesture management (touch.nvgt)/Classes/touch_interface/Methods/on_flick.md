# on_flick
Called when the user has swiped quickly.

`void touch_interface::on_flick(touch_screen_finger@ finger, int direction, float velocity);`

## Arguments:
* touch_screen_finger@ finger: the finger that performed the flick.
* int direction: the direction (see `swipe_touch_directions`).
* float velocity: the speed in screens per second.

## Remarks:
A flick is a swipe that is faster than `touch_gesture_manager::flick_velocity_threshold`. `on_swipe` isn't called for it. If speed doesn't matter to you, override this method and call `on_swipe(finger, direction)` in it.
