# touch_screen_finger
A finger that is or was on the touch screen. An object of this class is passed to the methods of a `touch_interface`.

## Remarks:
You never create these objects yourself. A new one is made each time that a finger is put down, so you can compare handles to find out whether two gestures come from the same touch.

The properties are:
* float x and float y: the current position, from 0.0 to 1.0. Read only.
* vector start_pos: the position where the finger was put down.
* vector current_pos: the current position.
* vector last_swipe_pos: the position at which the last segment of a swipe was recognized.
* float pressure: the pressure when the finger was put down, from 0.0 to 1.0. It isn't updated afterwards. Read only.
* int64 active_time: the number of milliseconds since the finger was put down. Read only.
* uint64 creation_time: the value of `ticks()` at that moment.
* int64 id: a number that identifies the finger while it's down.
* bool is_released: has the finger been lifted?
* bool has_swiped: has this finger performed a swipe?
* int[] swipe_sequence: the directions of the swipe so far (see `swipe_touch_directions`).
* bool is_long_press_triggered: has a long press been reported?
* bool is_moving_too_much_for_hold: has the finger moved too far for a long press?
* int[] last_keys_pressed: the keys pressed by a `touch_keyboard_interface`, which are released when the finger is lifted.
* touch_finger internal_finger: the original information from the engine.

The method `void update_position(float nx, float ny, float pressure)` is called by the manager.
