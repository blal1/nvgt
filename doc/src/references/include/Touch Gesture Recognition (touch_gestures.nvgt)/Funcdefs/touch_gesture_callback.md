# touch gesture callbacks
The signatures of the functions that a `touch_gesture_recognizer` can call.

1. `funcdef void touch_gesture_callback(touch_gesture@ gesture);`
2. `funcdef bool touch_tap_wait_callback(uint taps, uint fingers);`

## Arguments (1):
* touch_gesture@ gesture: the gesture, or the next phase of one that lasts for a while.

## Arguments (2):
* uint taps: how many taps there have been so far.
* uint fingers: the number of fingers that tapped.

## Returns (2):
bool: true to wait for further taps, false to report these taps right away because no gesture that begins with more taps is of interest.

## Remarks:
The first is passed to the constructor of the recognizer or assigned to its `callback` property, the second is assigned to `tap_wait_callback`. The interfaces of this include set them by themselves.
