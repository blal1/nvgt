# in_bounds
Determines whether a point is in the area of this interface.

`bool touch_interface::in_bounds(float x, float y);`

## Arguments:
* float x: the horizontal position, from 0.0 to 1.0.
* float y: the vertical position, from 0.0 to 1.0.

## Returns:
bool: true if the point belongs to this interface, false otherwise.

## Remarks:
Override this for an area that isn't a rectangle, or that is only active at certain times. It's only called if the `coordinated` property is true, so either pass an area to the constructor or set that property yourself.

The point is always the one where the finger was put down.

## Example
```NVGT
#include "touch.nvgt"
#include "speech.nvgt"

class round_button : touch_interface {
	round_button(touch_gesture_manager@ parent) {
		super(parent);
		coordinated = true; // Otherwise in_bounds would be ignored.
	}
	bool in_bounds(float x, float y) {
		return (x - 0.5) * (x - 0.5) + (y - 0.5) * (y - 0.5) < 0.04; // Within 0.2 of the center.
	}
	void on_single_tap(touch_screen_finger@ finger, uint finger_count) { speak("You hit the button."); }
}

touch_gesture_manager touch;

void main() {
	show_window("Round button");
	touch.add_touch_interface(round_button(touch));
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) {
		wait(5);
		touch.monitor();
	}
}
```
