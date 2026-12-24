# on_long_press
Called once when a finger has been held still for a while.

`void touch_interface::on_long_press(touch_screen_finger@ finger, uint finger_count);`

## Arguments:
* touch_screen_finger@ finger: the finger that is held.
* uint finger_count: the number of fingers used.

## Remarks:
The time is set by `touch_gesture_manager::long_press_time`, and `hold_jitter_threshold` determines how much the finger can move. No tap is reported when the finger is lifted afterwards.

If several fingers are held, it's called for each of them.
