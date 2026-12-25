# Touch Gesture Recognition (touch_gestures.nvgt)
This include extends touch.nvgt with a more precise recognition of gestures. Besides taps and swipes it knows drags, pinches, rotations, circles, swipes from the edge of the screen, and gestures made while another finger is held. It also contains an on-screen joystick, buttons and exploring by touch, as in a screen reader.

`#include "touch_gestures.nvgt"`

* `touch_gesture_interface`: receives gestures through methods that you override.
* `touch_gesture_keyboard_interface`: presses keys when gestures are made.
* `touch_joystick_interface`: an analog stick under the finger.
* `touch_button_interface`: a button that is down as long as a finger is on it.
* `touch_explore_interface`: items on the screen that the user finds by sliding a finger.
* `touch_gesture`: describes a gesture.
* `touch_gesture_recognizer`: the detection itself, with its settings.

All of these interfaces are added to a `touch_gesture_manager`, which comes from touch.nvgt. That include is included automatically.

## Requirements
The include works on all platforms and needs no plugin. On a computer without a touch screen it does nothing. Create one manager as a global variable, and call its `monitor()` method in every pass of your game loop, in the main thread. The game must have a window.

## Example
```NVGT
#include "touch_gestures.nvgt"
#include "speech.nvgt"

touch_gesture_manager touch;

void main() {
	show_window("Gestures");
	touch.add_touch_interface(touch_gesture_keyboard_interface(touch, {{"swipe_left1f", KEY_LEFT}, {"swipe_right1f", KEY_RIGHT}, {"double_tap1f", KEY_RETURN}, {"long_press1f", KEY_SPACE}}));
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) {
		wait(5);
		touch.monitor();
		if (key_pressed(KEY_LEFT)) speak("Left");
		if (key_pressed(KEY_RIGHT)) speak("Right");
		if (key_pressed(KEY_RETURN)) speak("Enter");
		if (key_pressed(KEY_SPACE)) speak("Holding");
		if (key_released(KEY_SPACE)) speak("Released");
	}
}
```
