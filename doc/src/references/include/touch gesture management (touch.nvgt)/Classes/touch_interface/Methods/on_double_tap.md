# on_double_tap
Called when the user has tapped twice in a row.

`void touch_interface::on_double_tap(touch_screen_finger@ finger, uint finger_count);`

## Arguments:
* touch_screen_finger@ finger: the last finger that was lifted.
* uint finger_count: the number of fingers used.

## Remarks:
This is only called if you override `is_tap_chain_supported` as well. See there.
