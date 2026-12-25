# touch_gesture_keyboard_interface
Converts gestures to simulated keyboard input.

`touch_gesture_keyboard_interface(touch_gesture_manager@ parent, dictionary@ map, float minx = TOUCH_UNCOORDINATED, float maxx = TOUCH_UNCOORDINATED, float miny = TOUCH_UNCOORDINATED, float maxy = TOUCH_UNCOORDINATED);`

## Arguments:
* touch_gesture_manager@ parent: The manager this interface will be added to.
* dictionary@ map: Gesture names associated with a keycode or an int[] of them, see touch_gesture for the list of names.
* float minx, maxx, miny, maxy = TOUCH_UNCOORDINATED: The normalized bounds of this interface, default for the entire screen.

## Remarks:
Maps written for `touch_keyboard_interface` can be used as they are, except that the names of flicks and compound swipes contain the real number of fingers here, while they always end with 1f there.

Keys mapped to a long press, drag, pinch or rotation are held down until the gesture ends. Keys mapped to other gestures are pressed and released immediately, unlike in touch_keyboard_interface where the key for a swipe is held until the finger is lifted.

Taps are only delayed when a gesture starting with more taps is mapped for the same number of fingers.

## Other members:
* `dictionary keymap`: the current assignments, which you can change at any time.
* `int[]@ get_mapped_keys(touch_gesture@ gesture);`: returns the keys for the most specific name of a gesture that is in the map, or null if none is.
* `void press_keys(int[]@ keys);` and `void release_keys(int[]@ keys);`: simulate the keys. Override both to do something else with them.
* `void on_gesture(touch_gesture@ gesture);`: does the work. If you override it, call the version of this class too.

## Example
```NVGT
#include "touch_gestures.nvgt"
#include "speech.nvgt"

touch_gesture_manager touch;

void main() {
	show_window("Example");
	touch.add_touch_interface(touch_gesture_keyboard_interface(touch, {
		{"swipe_left1f", KEY_LEFT},
		{"swipe_right1f", KEY_RIGHT},
		{"double_tap1f", KEY_RETURN},
		{"long_press1f", KEY_SPACE}, // Held down for as long as the finger is.
		{"pinch_in2f", KEY_MINUS},
		{"circle_clockwise1f", KEY_R}
	}));
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) {
		wait(5);
		touch.monitor();
		int[]@ keys = keys_pressed();
		for (uint i = 0; i < keys.length(); i++) speak(get_key_name(keys[i]));
	}
}
```
