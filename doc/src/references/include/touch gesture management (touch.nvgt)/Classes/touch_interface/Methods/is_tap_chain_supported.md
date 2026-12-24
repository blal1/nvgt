# is_tap_chain_supported
Tells the manager whether this interface is interested in a longer sequence of taps.

`bool touch_interface::is_tap_chain_supported(uint tap_count, uint finger_count);`

## Arguments:
* uint tap_count: the number of taps that there would be with one more.
* uint finger_count: the number of fingers used.

## Returns:
bool: true to wait for another tap, false to report the taps so far at once.

## Remarks:
This is called after every tap. The base class returns false, so only single taps are ever reported. To receive double taps, override this and return `tap_count <= 2`, and for triple taps `tap_count <= 3`.

While this returns true, taps are only reported after `touch_gesture_manager::tap_max_delay` milliseconds, because another one could follow. `on_released_finger` is then called before the method for the tap.
