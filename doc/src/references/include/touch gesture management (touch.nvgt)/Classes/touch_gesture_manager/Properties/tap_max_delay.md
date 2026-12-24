# tap_max_delay
How long to wait after a tap for another one before the tap is reported, in milliseconds.

`uint touch_gesture_manager::tap_max_delay = 250;`

## Remarks:
When an interface supports both single and double taps, a single tap can't be reported until it's certain that no second one follows. This is the time that is waited. Higher values make double taps easier, but the response to a single tap slower.

There is no wait if the interface has no use for a longer sequence of taps, as `is_tap_chain_supported` tells the manager.
