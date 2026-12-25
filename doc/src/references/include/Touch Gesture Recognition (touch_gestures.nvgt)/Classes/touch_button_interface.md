# touch_button_interface
A part of the screen that is a button, which is down as long as a finger is on it.

`touch_button_interface(touch_gesture_manager@ parent, int key = 0, float minx = TOUCH_UNCOORDINATED, float maxx = TOUCH_UNCOORDINATED, float miny = TOUCH_UNCOORDINATED, float maxy = TOUCH_UNCOORDINATED);`

## Arguments:
* touch_gesture_manager@ parent: the manager to which you'll add this interface.
* int key = 0: the key to hold while the button is down, or 0 for none.
* float minx, maxx, miny, maxy = TOUCH_UNCOORDINATED: the area of the button, from 0.0 to 1.0. The default is the whole screen.

## Remarks:
A tap is only recognized when the finger is lifted, and sometimes later, if it could become a double tap. That is too late to shoot or to jump. This button reacts at the moment that the finger lands, and it can be held.

If several fingers are on the button, it is released when the last one leaves.

These are the methods:
* `void on_press();` and `void on_release();`: called when the button goes down and up. Override them to react without a key.
* `void press_key(int key);` and `void release_key(int key);`: simulate the key. Override both to do something else.
* `void force_release_all();`: releases the button at once.

These are the properties:
* bool down: is a finger on the button? This is read only.
* int key: the key from the constructor. A change applies the next time that the button is pressed.
* bool release_on_exit = false: if this is true, the button is also released when the finger slides out of its area. Otherwise only lifting the finger releases it, which is safer for a player who can't see the edges.

## Example
```NVGT
#include "touch_gestures.nvgt"
#include "speech.nvgt"

touch_gesture_manager touch;

void main() {
	show_window("Example");
	// The left half of the screen walks, the right half shoots.
	touch_button_interface walk(touch, KEY_UP, 0, 0.5, 0, 1);
	touch_button_interface shoot(touch, KEY_SPACE, 0.5, 1, 0, 1);
	touch.add_touch_interface(walk);
	touch.add_touch_interface(shoot);
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) {
		wait(5);
		touch.monitor();
		if (key_pressed(KEY_UP)) speak("Walking");
		if (key_released(KEY_UP)) speak("Standing");
		if (key_pressed(KEY_SPACE)) speak("Bang");
	}
}
```
