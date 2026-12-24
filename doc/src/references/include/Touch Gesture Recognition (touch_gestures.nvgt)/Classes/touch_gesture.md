# touch_gesture
Describes a gesture received from a touch_gesture_interface or touch_gesture_recognizer.

`touch_gesture(touch_gesture_type type);`

You only need to create one yourself for testing.

## Gestures:
The names below can be used in the map of a touch_gesture_keyboard_interface, followed by the number of fingers and the letter f, for example `swipe_left2f`. Directions are left, right, up and down, as well as up_left, up_right, down_left and down_right if `recognizer.eight_way` is true. When several names apply to a gesture, the most specific one that is mapped is used.

* touch_gesture_tap: single_tap, double_tap, triple_tap (or tripple_tap), 4_tap and so on. Touches shorter than long_press_time.
* touch_gesture_long_press: long_press, double_tap_hold, triple_tap_hold and so on. Fingers held still, optionally after some taps. Lasts until the fingers are lifted.
* touch_gesture_swipe: swipe_left, long_swipe_left, flick_left, edge_swipe_left. A quick movement. Long swipes cover much of the screen, flicks are very fast, and edge swipes start at the side of the screen. For example edge_swipe_left starts at the right edge and moves left.
* touch_gesture_compound_swipe: swipe_up_down, swipe_right_down_left and so on. Several swipes without lifting the fingers.
* touch_gesture_circle: circle_clockwise, circle_counterclockwise. A circle drawn on the screen. See the turns property.
* touch_gesture_drag: drag, drag_left, hold_drag, hold_drag_left, double_tap_drag, double_tap_drag_left. A slower movement which lasts until a finger is lifted, optionally after a long press or taps. The direction is the one in which it began.
* touch_gesture_pinch: pinch_in, pinch_out. At least 2 fingers move closer together or apart. See the scale property.
* touch_gesture_rotate: rotate_clockwise, rotate_counterclockwise. At least 2 fingers turn around each other. See the angle property.
* touch_gesture_split_tap: split_tap. A finger taps while another is being held. The number of fingers doesn't include the one being held.
* touch_gesture_anchored_swipe: anchored_swipe_left. A finger swipes while another is being held. The number of fingers doesn't include the one being held.

## Phases:
Long presses, drags, pinches and rotations are reported with a phase of touch_gesture_began, then touch_gesture_changed each time the fingers move (except for long presses), and finally touch_gesture_ended, or touch_gesture_cancelled if the system interrupted the touch. All other gestures are only reported once, as touch_gesture_ended.

## Properties:
* touch_gesture_type type; touch_gesture_phase phase;
* uint fingers: number of fingers.
* uint taps: number of taps, or for a long press or drag the number of taps just before it.
* float x, y, start_x, start_y, dx, dy: current position, starting position and difference between them for the center of the fingers, normalized from 0.0 to 1.0 over the window.
* int direction, main_direction: from the swipe_touch_directions enum, or -1. main_direction is never diagonal.
* int[] directions: each part of a compound swipe.
* float distance, velocity: in fractions of the shortest side of the window, per second for velocity.
* bool flick, long_distance, from_edge: extra information for swipes.
* bool after_hold: whether a drag began from a long press.
* bool clockwise; float turns: for circles, clockwise is also set for rotations.
* float scale, angle: for pinches and rotations, scale is above 1.0 if the fingers moved apart and angle is in degrees, positive if clockwise.
* uint64 duration: in milliseconds.
* string name (read-only): the most specific name of this gesture. The method `string[]@ get_names();` returns all of them, the most specific first.
