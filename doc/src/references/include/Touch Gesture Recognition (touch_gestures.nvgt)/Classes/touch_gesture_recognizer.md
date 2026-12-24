# touch_gesture_recognizer
The gesture detection used by touch_gesture_interface, available from its recognizer property.

`touch_gesture_recognizer(touch_gesture_callback@ callback = null);`

## Properties:
Distances are in fractions of the shortest side of the window unless noted, and times in milliseconds.
* bool eight_way = false: report diagonal directions. Interfaces set it to touch_enable_8_way_swipes when they are created.
* bool immediate_swipes = false: report swipes while the finger is still moving. This is more responsive, but disables long swipes, compound swipes, circles, and drags without a long press.
* uint max_taps = 3: taps are reported without waiting when this count is reached. Set it to 1 if you only need single taps. Not used by touch_gesture_keyboard_interface.
* uint tap_interval = 250: maximum time between taps.
* float tap_max_distance = 0.25: maximum distance between taps of 1 finger.
* uint long_press_time = 500: how long to hold for a long press.
* uint anchor_time = 250: a finger that lands this long after the previous one can perform split taps and anchored swipes.
* uint swipe_max_time = 400: movements that continue in one direction for longer are drags. Set it to 0 to receive drags as soon as possible, in which case there will be almost no swipes.
* float move_threshold = 0.05: movement that is ignored as jitter.
* float swipe_min_distance = 0.12: minimum length of a swipe, or of each part of a compound swipe.
* float long_swipe_distance = 0.6: minimum length of a long swipe.
* float flick_velocity = 3.5: minimum speed of a flick, per second.
* float edge_size = 0.04: normalized size of the borders where edge swipes begin.

* touch_gesture_callback@ callback: the function that receives the gestures.
* touch_tap_wait_callback@ tap_wait_callback = null: a function that decides whether to wait for further taps. If it is set, max_taps isn't used.
* bool touching: true while at least one finger is on the surface. Read only.
* bool has_pending_taps: true while taps are held back because more may follow. Read only.

## Methods:
The recognizer can be used without a touch screen, for example to replay or test input. All of these take the current time as their last argument.
* `void finger_down(uint64 id, float x, float y, uint64 now);`
* `void finger_move(uint64 id, float x, float y, uint64 now);`
* `void finger_up(uint64 id, float x, float y, uint64 now);`
* `void finger_cancel(uint64 id, uint64 now);`
* `void update(uint64 now);`: must be called regularly.
* `void reset(uint64 now);`: cancels everything in progress.
* `void set_surface_size(float width, float height);`: used to correct distances, only the proportions matter. Ignored while a finger is down.

Besides these, `float get_distance(float dx, float dy)` converts a normalized distance to the unit used by the properties.
