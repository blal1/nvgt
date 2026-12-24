# touch_keyboard_interface
An interface that turns gestures into simulated key presses.

`touch_keyboard_interface(touch_gesture_manager@ parent, dictionary@ map, float minx = TOUCH_UNCOORDINATED, float maxx = TOUCH_UNCOORDINATED, float miny = TOUCH_UNCOORDINATED, float maxy = TOUCH_UNCOORDINATED);`

## Arguments:
* touch_gesture_manager@ parent: the manager to which you'll add this interface.
* dictionary@ map: the names of the gestures and the keys that they press (see remarks).
* float minx, maxx, miny, maxy = TOUCH_UNCOORDINATED: the area of the screen that belongs to this interface, from 0.0 to 1.0. The default is the whole screen.

## Remarks:
Each key of the dictionary is the name of a gesture followed by the number of fingers and the letter f. For example, "swipe_right2f" is a swipe to the right with 2 fingers. The value is a key code such as `KEY_RETURN`, or an array of type `int[]` with several of them that are pressed together.

The key goes down when the gesture is recognized and up when the finger is lifted. This means that the user can swipe and hold the finger to walk, if your game checks `key_down`.

## Names of gestures:
* Taps: single_tap, double_tap, tripple_tap (with two p's), 4_tap and 5_tap.
* Swipes: swipe_left, swipe_right, swipe_up and swipe_down.
* Diagonal swipes: swipe_up_left, swipe_up_right, swipe_down_left and swipe_down_right. They require `touch_enable_8_way_swipes` to be true. If no key is assigned to a diagonal swipe, the nearest of the four main directions is used.
* Flicks, which are fast swipes: flick_left, flick_right, flick_up and flick_down. The number of fingers is always written as 1f. If no key is assigned to a flick, it counts as a swipe.
* Compound swipes, with the directions in order: for example swipe_down_right for an L. The number of fingers is always written as 1f. The key goes down and up again when the finger is lifted. Note that the first direction alone also presses the key of the simple swipe.
* long_press.

## Limits:
If you assign keys to both a single tap and a double tap with the same number of fingers, the single tap is only recognized after the finger has been lifted, when no second tap has followed. In this version of the include, its key then stays down, as nothing releases it. The same goes for a double tap if there is also a triple tap. A second tap releases nothing either. Until this is fixed, either use only one of these gestures, or release the keys yourself as in the second example.

## Other members:
* dictionary keymap: the current assignments, which you can change at any time.
* int[] active_pressed_keys: the keys that this interface holds down at the moment.
* void force_release_all(): releases all of them.
* string get_tap_key_name(uint tap_count, uint finger_count): returns the name of a tap, such as "double_tap1f".
* bool simulate_mapped_key(string keyname, int[]&out key_codes = void): presses the keys assigned to a gesture, given its full name. The keys that were pressed are stored in the second argument. Returns false if nothing is assigned.
* bool trigger_mapped_key(string base_name, uint fingers, int[]&out result_codes = void): the same, with the name and the number of fingers separate.

## Example
```NVGT
#include "touch.nvgt"
#include "speech.nvgt"

touch_gesture_manager touch;

void main() {
	show_window("Touch keyboard");
	int[] save = {KEY_LCTRL, KEY_S};
	dictionary@ gestures = {
		{"swipe_left1f", KEY_LEFT},
		{"swipe_right1f", KEY_RIGHT},
		{"double_tap1f", KEY_RETURN},
		{"tripple_tap2f", save},
		{"long_press1f", KEY_SPACE},
		{"flick_up1f", KEY_PAGEUP},
		{"swipe_left2f", KEY_ESCAPE}
	};
	touch.add_touch_interface(touch_keyboard_interface(touch, gestures));
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		touch.monitor();
		if (key_pressed(KEY_LEFT)) speak("Left");
		if (key_pressed(KEY_RIGHT)) speak("Right");
		if (key_pressed(KEY_RETURN)) speak("Enter");
		if (key_pressed(KEY_SPACE)) speak("Space");
		if (key_pressed(KEY_PAGEUP)) speak("Page up");
		if (key_down(KEY_LCTRL) and key_pressed(KEY_S)) speak("Save");
	}
}
```

This example uses both single and double taps, and releases the keys of taps that would otherwise stay down:

```NVGT
#include "touch.nvgt"
#include "speech.nvgt"

touch_gesture_manager touch;

void main() {
	show_window("Single and double taps");
	touch_keyboard_interface keys(touch, {{"single_tap1f", KEY_SPACE}, {"double_tap1f", KEY_RETURN}, {"swipe_left2f", KEY_ESCAPE}});
	touch.add_touch_interface(keys);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (touch.current_finger_count == 0) keys.force_release_all(); // No finger on the screen, so no key should be down.
		touch.monitor();
		if (key_pressed(KEY_SPACE)) speak("Single tap");
		if (key_pressed(KEY_RETURN)) speak("Double tap");
	}
}
```
