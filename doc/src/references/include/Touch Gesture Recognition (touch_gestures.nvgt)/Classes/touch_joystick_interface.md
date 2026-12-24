# touch_joystick_interface
An analog stick that appears wherever a finger lands within its bounds.

`touch_joystick_interface(touch_gesture_manager@ parent, float minx = TOUCH_UNCOORDINATED, float maxx = TOUCH_UNCOORDINATED, float miny = TOUCH_UNCOORDINATED, float maxy = TOUCH_UNCOORDINATED);`

## Remarks:
Read the x and y properties, from -1.0 to 1.0 with y being positive downwards, or call `set_keys(left, right, up, down)` to have it hold keys. The active, strength and direction properties are also available, and on_change() can be overridden.

If you remove this interface from its manager while a finger may be on it, call `force_release_all()`, which centers the stick and releases its keys.

The radius (0.15), dead_zone (0.25) and eight_way (true) properties can be changed.

## Example
```NVGT
// Move with the left thumb while using gestures with the right one.
touch_joystick_interface stick(touch, 0, 0.5, 0, 1);
stick.set_keys(KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN);
touch.add_touch_interface(stick);
touch.add_touch_interface(touch_gesture_keyboard_interface(touch, {{"single_tap1f", KEY_SPACE}}, 0.5, 1, 0, 1));
```
