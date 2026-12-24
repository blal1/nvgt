# on_single_tap
Called when the user has tapped once.

`void touch_interface::on_single_tap(touch_screen_finger@ finger, uint finger_count);`

## Arguments:
* touch_screen_finger@ finger: the last finger that was lifted.
* uint finger_count: the number of fingers used.

## Remarks:
Unless you override `is_tap_chain_supported`, this is called for each tap of a double tap too.
