# on_swipe
Called when the user has swiped in any direction.

`void touch_interface::on_swipe(touch_screen_finger@ finger, int direction);`

## Arguments:
* touch_screen_finger@ finger: the finger that performed the swipe.
* int direction: the direction (see `swipe_touch_directions`).

## Remarks:
The base class calls the method for the direction, such as `on_swipe_left`. If you override this one, those are no longer called unless you do it yourself.

A swipe is reported while the finger is still moving, as soon as it has covered the distance set by `touch_gesture_manager::swipe_min_dist`, or by `touch_gesture_manager::swipe_segment_threshold` if that is 0. It's only reported once until the finger is lifted. Fast swipes go to `on_flick` instead.

If several fingers swipe, this is called for each of them. `max_fingers_in_sequence` contains their number.
