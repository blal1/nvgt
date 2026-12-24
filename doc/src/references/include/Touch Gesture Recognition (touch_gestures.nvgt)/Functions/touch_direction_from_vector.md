# touch_direction_from_vector
Finds the direction of a movement on the screen.

`int touch_direction_from_vector(float x, float y, bool eight_way = false);`

## Arguments:
* float x: the horizontal distance, positive to the right.
* float y: the vertical distance, positive downwards.
* bool eight_way = false: should diagonal directions be returned too?

## Returns:
int: a value of the `swipe_touch_directions` enum, or -1 if both distances are 0.

## Remarks:
The function `detect_swipe_direction` of touch.nvgt does the same, but uses the global setting `touch_enable_8_way_swipes`.

## Example
```NVGT
#include "touch_gestures.nvgt"

void main() {
	alert("Direction", get_swipe_name(touch_direction_from_vector(0.3, 0.25, true))); // down_right
}
```
