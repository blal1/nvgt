# touch_enable_8_way_swipes
Should diagonal swipes be detected as well?

`bool touch_enable_8_way_swipes = false;`

## Remarks:
If this is false, every swipe is reported as left, right, up or down, whichever is closest. Keep it that way unless you need the diagonals, because users then don't have to swipe as precisely.
