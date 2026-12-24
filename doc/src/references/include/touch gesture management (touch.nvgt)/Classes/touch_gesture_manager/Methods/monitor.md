# monitor
Detects long presses and completes sequences of taps. This also tells the manager that your program is ready for gestures.

`void touch_gesture_manager::monitor();`

## Remarks:
Call this in every loop of your game, right after `wait`. If it hasn't been called for 250 milliseconds, new touches are ignored. A menu or dialog that runs its own loop therefore can't be operated by touch, unless it has a callback from which you can call this method.

The methods of your interfaces are called during `wait` for swipes and some of the taps, and during `monitor` for the rest.

## Example
```NVGT
#include "touch.nvgt"
#include "menu.nvgt"

touch_gesture_manager touch;

void check_touch(menu@ m, string data) {
	touch.monitor();
}

void main() {
	show_window("Menu with touch");
	touch.add_touch_interface(touch_keyboard_interface(touch, {{"swipe_left1f", KEY_UP}, {"swipe_right1f", KEY_DOWN}, {"double_tap1f", KEY_RETURN}, {"swipe_left2f", KEY_ESCAPE}}));
	menu m;
	m.intro_text = "Swipe right or left to move, double tap to choose.";
	@m.background_callback = check_touch;
	m.add_items({"Play", "Options", "Exit"});
	m.run();
}
```
