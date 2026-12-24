# key_repeating
Determines whether a key was just pressed or is being held down, with a repeat rate of your choice.

`bool key_repeating(int key, int repeat_delay, int prerepeat_delay);`

## Arguments:
* int key: the key to check.
* int repeat_delay: the number of milliseconds between two repetitions.
* int prerepeat_delay: the number of milliseconds for which the key must be held before it begins to repeat.

## Returns:
bool: true when the key is pressed, and again each time that it repeats.

## Remarks:
The built-in `key_repeating` function takes only a key and follows the keyboard settings of the user's operating system. This version is useful if the rate is part of the game, such as the speed at which a player walks. Mind the order: the delay between repetitions comes before the initial one.

Only one key can repeat at a time. If another key is checked and pressed while the first one is held, the first one stops repeating. The state is kept in the global variables `key_repeating_timer`, `key_repeating_last_key_pressed` and `key_repeating_status`, which you shouldn't need to touch.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Hold the right arrow");
	int position = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		// One step at once, then after half a second one step every 200 milliseconds.
		if (key_repeating(KEY_RIGHT, 200, 500)) {
			position++;
			speak("" + position);
		}
	}
}
```
