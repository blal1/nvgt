# flick_velocity_threshold
How fast a finger must move for a swipe to be reported as a flick.

`float touch_gesture_manager::flick_velocity_threshold = 1.5f;`

## Remarks:
The unit is screens per second, measured from the moment when the finger was put down until the swipe is recognized. A gesture is either a flick or a swipe, never both. A `touch_keyboard_interface` treats a flick as a swipe if no key is assigned to the flick.

Remember this if you write your own interface: quick swipes only arrive in `on_flick`. If you aren't interested in the difference, pass them on to `on_swipe` as in the example for `touch_interface`, or set this to a very high value.
