# Touch Gesture Management (touch.nvgt)
This include recognizes gestures such as taps, swipes and long presses on a touch screen. It can turn them into key presses, which makes a game written for the keyboard playable on a phone, or call methods that you write.

`#include "touch.nvgt"`

* `touch_gesture_manager`: watches the fingers and recognizes the gestures. You need one of these.
* `touch_keyboard_interface`: presses keys when gestures are made.
* `touch_interface`: the base class for objects that react to gestures in another way.
* `touch_screen_finger`: what is known about one finger.

If you need more gestures, such as pinches, drags, circles or exploring by touch, use touch_gestures.nvgt, which is built on this include.

## Requirements
The include works on all platforms and needs no plugin. On a computer without a touch screen it does nothing, so the same script can be used everywhere.

Create one manager as a global variable, and call its `monitor()` method in every pass of your game loop. The game must have a window, and must use the include in the main thread.

## Example
```NVGT
#include "touch.nvgt"
#include "speech.nvgt"

touch_gesture_manager touch;

void main() {
	show_window("Touch example");
	touch.add_touch_interface(touch_keyboard_interface(touch, {{"swipe_left1f", KEY_LEFT}, {"swipe_right1f", KEY_RIGHT}, {"double_tap1f", KEY_RETURN}}));
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) {
		wait(5);
		touch.monitor();
		if (key_pressed(KEY_LEFT)) speak("Left");
		if (key_pressed(KEY_RIGHT)) speak("Right");
		if (key_pressed(KEY_RETURN)) speak("Enter");
	}
}
```
