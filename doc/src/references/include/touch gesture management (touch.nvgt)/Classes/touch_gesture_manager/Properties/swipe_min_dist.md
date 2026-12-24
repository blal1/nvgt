# swipe_min_dist
How far a finger must move from where it was put down for a swipe to begin, as a fraction of the screen.

`float touch_gesture_manager::swipe_min_dist = 0;`

## Remarks:
While this is 0, `swipe_segment_threshold` is used instead. Set it if the first part of a swipe should have another length than those that follow in a compound swipe, for example a higher value to avoid accidental swipes.

A finger that moves less than this and is lifted before the time of a long press counts as a tap.
