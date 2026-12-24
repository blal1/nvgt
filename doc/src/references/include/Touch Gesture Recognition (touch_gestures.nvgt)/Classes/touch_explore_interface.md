# touch_explore_interface
Explore by touch, as in screen readers.

`touch_explore_interface(touch_gesture_manager@ parent, float minx = TOUCH_UNCOORDINATED, float maxx = TOUCH_UNCOORDINATED, float miny = TOUCH_UNCOORDINATED, float maxy = TOUCH_UNCOORDINATED);`

## Remarks:
Add items with this method, the coordinates being normalized over the whole window:

`touch_explore_item@ add_item(const string&in name, float minx, float maxx, float miny, float maxy);`

If items overlap, the last one added is on top. Then override these methods:
* `void on_item_enter(touch_explore_item@ item);`: the finger is now on this item, usually its name should be spoken.
* `void on_item_exit(touch_explore_item@ item);`: the item has lost focus.
* `void on_item_activate(touch_explore_item@ item);`: the user double tapped, or tapped with a second finger while holding the first one. If the activate_on_lift property is true, items are instead activated by lifting the finger from them.

An item gets focus when a finger slides onto it, rests on it for explore_delay milliseconds (150 by default), or taps it once. A double tap never moves the focus, so it can be performed anywhere on the screen.

An item keeps focus when the finger is lifted, it is available from the focused property. This class inherits from touch_gesture_interface, so other gestures can be used too. If you override on_gesture or on_raw_finger, make sure to call the version of this class.

These are the other members:
* `touch_explore_item@[] items`: all items, the last being on top.
* `touch_explore_item@ focused`: the item that has focus, or null.
* `bool activate_on_lift = false`: activate an item when the finger is lifted from it, as when typing on a phone.
* `uint explore_delay = 150`: how long a finger must rest on an item to focus it, in milliseconds.
* `void clear_items();`: removes all items. No item has focus afterwards, and `on_item_exit` isn't called.
* `touch_explore_item@ get_item_at(float x, float y);`: returns the topmost item at a position, or null.
* `void explore(float x, float y, bool sliding);`: moves the focus to what is at a position. If there is nothing, the focus is only removed if sliding is true.
* `void on_gesture(touch_gesture@ gesture);` and `void on_raw_finger(touch_screen_finger@ finger, touch_finger_phase phase);`: do the work.

## touch_explore_item
An item is an object of this class:

`touch_explore_item(const string&in name, float minx, float maxx, float miny, float maxy);`

Its properties have the same names as the arguments and can be changed at any time. The method `bool contains(float x, float y);` tells whether a position is inside the item. To store more about an item, derive a class from this one and add objects of it to the items array.

## Example
```NVGT
#include "touch_gestures.nvgt"
#include "speech.nvgt"

class board : touch_explore_interface {
	board(touch_gesture_manager@ manager) {
		super(manager);
		add_item("Attack", 0, 0.5, 0, 1);
		add_item("Defend", 0.5, 1, 0, 1);
	}
	void on_item_enter(touch_explore_item@ item) override { speak(item.name); }
	void on_item_activate(touch_explore_item@ item) override { speak("You chose " + item.name); }
}

void main() {
	show_window("Explore");
	touch_gesture_manager touch;
	touch.add_touch_interface(board(touch));
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) {
		wait(5);
		touch.monitor();
	}
}
```
