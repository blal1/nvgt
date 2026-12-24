# hold_jitter_threshold
How far a finger can move from where it was put down and still count as being held still, as a fraction of the screen.

`float touch_gesture_manager::hold_jitter_threshold = 0.05f;`

## Remarks:
Once a finger has moved further than this, it can no longer cause a long press or hold.
