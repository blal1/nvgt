# on_tap
Called when the user has tapped any number of times.

`void touch_interface::on_tap(touch_screen_finger@ finger, uint tap_count, uint finger_count);`

## Arguments:
* touch_screen_finger@ finger: the last finger that was lifted.
* uint tap_count: the number of taps in a row.
* uint finger_count: the number of fingers used.

## Remarks:
The base class calls `on_single_tap`, `on_double_tap` or `on_tripple_tap`. Override this one to receive longer sequences, together with `is_tap_chain_supported`.
