# multi_tap_timeout
The maximum time in milliseconds between two taps for them to belong to the same double or triple tap.

`uint touch_gesture_manager::multi_tap_timeout = 600;`

## Remarks:
In practice `tap_max_delay` ends a sequence of taps sooner. If users have trouble with double taps, increase that property first. This one only needs to be increased as well if `tap_max_delay` becomes greater than it.
