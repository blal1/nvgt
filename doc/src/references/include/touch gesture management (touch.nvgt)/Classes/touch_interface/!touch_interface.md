# touch_interface
The base class of the objects that receive gestures.

`touch_interface(touch_gesture_manager@ parent, float minx = TOUCH_UNCOORDINATED, float maxx = TOUCH_UNCOORDINATED, float miny = TOUCH_UNCOORDINATED, float maxy = TOUCH_UNCOORDINATED);`

## Arguments:
* touch_gesture_manager@ parent: the manager to which you'll add this interface.
* float minx, maxx, miny, maxy = TOUCH_UNCOORDINATED: the area of the screen that belongs to this interface, from 0.0 to 1.0. The default is the whole screen.

## Remarks:
This class does nothing with the gestures. Extend it and override the methods beginning with `on_` for the gestures that you want to react to, then attach an object of your class with `touch_gesture_manager::add_touch_interface`. If you only want gestures to press keys, use `touch_keyboard_interface` instead.

If you want double or triple taps, you must also override `is_tap_chain_supported`. The base version returns false, and every tap is then reported as a single tap.

These are the members that don't have a page of their own:
* touch_gesture_manager@ parent: the manager.
* float minx, maxx, miny, maxy: the area.
* bool coordinated: true if an area was given to the constructor. If this is false, the interface covers the whole screen and `in_bounds` isn't called.
* int max_fingers_in_sequence: the highest number of fingers that have been down on this interface at the same time since the first one was put down. The swipe methods aren't told how many fingers there are, but can look here.
* int current_fingers_in_bounds: the number of fingers that are down on this interface.
* uint tap_count, uint64 last_tap_time, vector last_tap_pos, tap_func@ last_tap_func, touch_screen_finger@ last_tapped_finger and uint current_tap_finger_count: used internally to count taps.
* bool raw_only = false: if this is true, no gestures are detected for this interface, and it only receives the movements of the fingers through `on_raw_finger`. The interfaces of touch_gestures.nvgt work this way.
* `void on_raw_finger(touch_screen_finger@ finger, touch_finger_phase phase);`: called for every event of a finger that was put down in the area, if `raw_only` is true. The phase is `touch_finger_phase_down`, `touch_finger_phase_move`, `touch_finger_phase_up`, or `touch_finger_phase_cancel` if the system took the finger away. After the last two, nothing more is received for that finger.
* `void force_release_all();`: does nothing here. `touch_keyboard_interface` and the interfaces of touch_gestures.nvgt override it.

## Example
```NVGT
#include "touch.nvgt"
#include "speech.nvgt"

class drum : touch_interface {
	drum(touch_gesture_manager@ parent) { super(parent); }
	bool is_tap_chain_supported(uint tap_count, uint finger_count) { return tap_count <= 2; } // Single and double taps.
	void on_single_tap(touch_screen_finger@ finger, uint finger_count) {
		speak(finger.x < 0.5 ? "Left drum" : "Right drum");
	}
	void on_double_tap(touch_screen_finger@ finger, uint finger_count) {
		speak("Drum roll");
	}
	void on_swipe_up(touch_screen_finger@ finger) {
		speak("Louder, with " + max_fingers_in_sequence + " fingers");
	}
	void on_flick(touch_screen_finger@ finger, int direction, float velocity) {
		on_swipe(finger, direction); // Treat fast swipes like slow ones.
	}
}

touch_gesture_manager touch;

void main() {
	show_window("Drum");
	touch.add_touch_interface(drum(touch));
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) {
		wait(5);
		touch.monitor();
	}
}
```
