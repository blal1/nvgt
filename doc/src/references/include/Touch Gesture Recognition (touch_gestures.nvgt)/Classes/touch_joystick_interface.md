# touch_joystick_interface
An analog stick that appears wherever a finger lands within its bounds.

`touch_joystick_interface(touch_gesture_manager@ parent, float minx = TOUCH_UNCOORDINATED, float maxx = TOUCH_UNCOORDINATED, float miny = TOUCH_UNCOORDINATED, float maxy = TOUCH_UNCOORDINATED);`

## Remarks:
Read the x and y properties, from -1.0 to 1.0 with y being positive downwards, or use `set_keys` to have it hold keys.

These are the methods:
* `void set_keys(int left, int right, int up, int down);`: sets the 4 keys. They are also available as the properties left_key, right_key, up_key and down_key. A value of 0 means no key.
* `void on_change();`: called when x or y has changed. Override it to react.
* `void press_key(int key);` and `void release_key(int key);`: simulate a key. Override both to do something else.
* `void set_offset(float dx, float dy);`: moves the stick to this distance from its center, in the unit of the radius. This is called when the finger moves, and useful for tests.
* `void on_raw_finger(touch_screen_finger@ finger, touch_finger_phase phase);`: receives the finger from the manager.

These properties are read only:
* bool active: is a finger on the stick?
* float strength: how far the stick is from the center, from 0.0 to 1.0.
* int direction: the direction from the `swipe_touch_directions` enum, or -1 if the stick is centered.

If you remove this interface from its manager while a finger is on it, the stick is centered and its keys are released at the next event of that finger. Call `force_release_all()` to do so at once.

These can be changed:
* float radius = 0.15: how far the finger must move for full strength, as a fraction of the shortest side of the window.
* float dead_zone = 0.25: the part of the radius around the center in which nothing happens.
* bool eight_way = true: can 2 keys be held at once to move diagonally?

## Example
```NVGT
#include "touch_gestures.nvgt"
#include "speech.nvgt"

touch_gesture_manager touch;

void main() {
	show_window("Example");
	// Move with the left thumb while using gestures with the right one.
	touch_joystick_interface stick(touch, 0, 0.5, 0, 1);
	stick.set_keys(KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN);
	touch.add_touch_interface(stick);
	touch.add_touch_interface(touch_gesture_keyboard_interface(touch, {{"single_tap1f", KEY_SPACE}}, 0.5, 1, 0, 1));
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) {
		wait(5);
		touch.monitor();
		int[]@ keys = keys_pressed();
		for (uint i = 0; i < keys.length(); i++) speak(get_key_name(keys[i]));
	}
}
```
