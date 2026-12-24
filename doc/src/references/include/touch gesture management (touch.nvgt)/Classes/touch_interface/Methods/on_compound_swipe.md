# on_compound_swipe
Called when a finger that has swiped in more than one direction is lifted.

`void touch_interface::on_compound_swipe(touch_screen_finger@ finger, int[] directions);`

## Arguments:
* touch_screen_finger@ finger: the finger that performed the swipe.
* int[] directions: the directions in order (see `swipe_touch_directions`).

## Remarks:
Drawing an L, for example, gives down and then right.

The first direction has already been reported by `on_swipe` or `on_flick` at that point, because it isn't known then whether the finger will turn. Don't assign something to a simple swipe that would disturb a compound swipe beginning in the same direction.
