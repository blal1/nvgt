# swipe_segment_threshold
How far a finger must move for a swipe to be recognized, as a fraction of the screen.

`float touch_gesture_manager::swipe_segment_threshold = 0.1f;`

## Remarks:
This applies to every segment of a swipe: the first one, and those that follow a change of direction in a compound swipe. Set `swipe_min_dist` to use another distance for the first one.

A finger that moves less than this and is lifted before the time of a long press counts as a tap.
