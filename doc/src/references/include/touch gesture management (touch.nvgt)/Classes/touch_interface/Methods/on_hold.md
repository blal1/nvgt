# on_hold
Called over and over while a finger is held still after a long press.

`void touch_interface::on_hold(touch_screen_finger@ finger, uint finger_count);`

## Arguments:
* touch_screen_finger@ finger: the finger that is held.
* uint finger_count: the number of fingers used.

## Remarks:
This is called each time that you call `monitor`, so perhaps 200 times per second. Use a timer if something should be repeated at a slower rate. The first call comes right after `on_long_press`.

If several fingers are held, it's called for each of them.
