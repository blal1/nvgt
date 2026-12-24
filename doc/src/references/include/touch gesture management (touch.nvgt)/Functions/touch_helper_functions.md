# Touch helper functions
Small functions that the include uses, and that can be handy in your own interfaces.

1. `int detect_swipe_direction(vector diff);`
2. `string get_swipe_name(int dir);`
3. `bool simulate_keys_down(int[] keys);`
4. `bool simulate_keys_up(int[] keys);`

## Arguments (1):
* vector diff: a movement, that is the new position minus the old one.

## Arguments (2):
* int dir: a direction (see `swipe_touch_directions`).

## Arguments (3 and 4):
* int[] keys: the key codes to press or release.

## Returns (1):
int: the direction of the movement, or -1 if there is none. Diagonal directions are only returned if `touch_enable_8_way_swipes` is true.

## Returns (2):
string: the name, such as "left" or "up_right", or an empty string if the direction isn't valid.

## Returns (3 and 4):
bool: true if all of the keys were simulated, false if at least one failed.

## Example
```NVGT
#include "touch.nvgt"

void main() {
	vector movement(0.3, 0.1); // Mostly to the right, and a little down.
	alert("Direction", get_swipe_name(detect_swipe_direction(movement)));
}
```
