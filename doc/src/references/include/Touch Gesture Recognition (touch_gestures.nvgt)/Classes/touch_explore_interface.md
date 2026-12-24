# touch_explore_interface
Explore by touch, as in screen readers.

`touch_explore_interface(touch_gesture_manager@ parent, float minx = TOUCH_UNCOORDINATED, float maxx = TOUCH_UNCOORDINATED, float miny = TOUCH_UNCOORDINATED, float maxy = TOUCH_UNCOORDINATED);`

## Remarks:
Add items with `add_item(name, minx, maxx, miny, maxy)`, the coordinates being normalized over the whole window. If items overlap, the last one added is on top. Then override these methods:
* void on_item_enter(touch_explore_item@ item): the finger is now on this item, usually its name should be spoken.
* void on_item_exit(touch_explore_item@ item): the item has lost focus.
* void on_item_activate(touch_explore_item@ item): the user double tapped, or tapped with a second finger while holding the first one. If the activate_on_lift property is true, items are instead activated by lifting the finger from them.

An item gets focus when a finger slides onto it, rests on it for explore_delay milliseconds (150 by default), or taps it once. A double tap never moves the focus, so it can be performed anywhere on the screen.

An item keeps focus when the finger is lifted, it is available from the focused property. This class inherits from touch_gesture_interface, so other gestures can be used too. If you override on_gesture or on_raw_finger, make sure to call the version of this class.
