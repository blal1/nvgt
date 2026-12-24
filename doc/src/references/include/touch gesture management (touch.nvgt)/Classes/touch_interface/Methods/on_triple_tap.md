# on_tripple_tap
Called when the user has tapped three times in a row.

`void touch_interface::on_tripple_tap(touch_screen_finger@ finger, uint finger_count);`

## Arguments:
* touch_screen_finger@ finger: the last finger that was lifted.
* uint finger_count: the number of fingers used.

## Remarks:
Mind the spelling with two p's. A method called on_triple_tap would never be called.

This is only called if you override `is_tap_chain_supported` as well. See there.
