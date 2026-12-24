# on_swipe_down_right
Called when the user has swiped diagonally down and to the right.

`void touch_interface::on_swipe_down_right(touch_screen_finger@ finger);`

## Arguments:
* touch_screen_finger@ finger: the finger that performed the swipe.

## Remarks:
Diagonal swipes are only detected if `touch_enable_8_way_swipes` is true.
