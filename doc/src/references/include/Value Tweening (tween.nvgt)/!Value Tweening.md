# Value Tweening (tween.nvgt)
This include changes numbers over time: the volume of music that fades out, the pan of a passing car or the position of a lift. A `tween` goes from one value to another in a given time, and an easing function decides whether it does so evenly, starts slowly, slows down at the end or bounces.

## Example
```NVGT
#include "tween.nvgt"

void show(tween@ t) { println("Height: " + round(t.value, 1)); }
void landed(tween@ t) { println("The ball lies on the ground."); }

void main() {
	tween_group tweens;
	tween@ ball = tweens.add(tween(10, 0, 1000, ease_out_bounce));
	@ball.on_update = show;
	@ball.on_finish = landed;
	while (tweens.size > 0) {
		wait(50);
		tweens.update();
	}
}
```

## tween
`tween(double start, double end, uint64 duration, easing_function@ easing = ease_linear);`

### Arguments:
* double start: the first value.
* double end: the last value.
* uint64 duration: the time between them in milliseconds.
* easing_function@ easing = ease_linear: the easing function.

### Methods
* `bool update();` Calls the callbacks. Returns false once the tween has finished. You don't need it if you only read `value`.
* `void pause();` and `void resume();` stop and continue the time of the tween.
* `void restart();` Starts from the beginning.
* `void retarget(double end, uint64 duration);` Continues from the present value to a new one, without a jump. This resets `delay` and `repeats`.
* `vector interpolate(const vector&in from, const vector&in to) const;` Returns the position between two others that matches the progress, to move something in several dimensions with one tween.

### Properties
* `double value` (read-only): the present value.
* `double progress` (read-only): the present value on a scale where 0 is the start and 1 the end. Some easing functions leave this range for a moment.
* `bool finished` (read-only), `bool paused` (read-only).
* `uint64 elapsed`: the milliseconds since the start, including the delay. It can be set to jump to another time.
* `double start`, `double end`, `uint64 duration`, `easing_function@ easing`: the values given to the constructor.
* `uint64 delay`: milliseconds to wait before the first change, 0 by default.
* `int repeats`: how many times to run again after the first time, 0 by default. -1 repeats without end.
* `bool alternate`: if true, every second run goes backwards. Together with `repeats = -1`, the value swings between start and end.
* `tween_callback@ on_update`, `tween_callback@ on_finish`: called by `update()`. The last value is always passed to `on_update` before `on_finish` is called.
* `dictionary user`: free storage for your own data, such as the sound that a callback should change.

## tween_group
Updates any number of tweens and forgets those that have finished.

* `tween@ add(tween@ t);` Adds a tween and returns it.
* `bool remove(tween@ t);` Removes a tween. Returns false if it isn't in the group.
* `void update();` Call this in your main loop.
* `void pause();`, `void resume();` and `void clear();` affect all tweens of the group.
* `uint size` (read-only): the number of tweens.

## Easing functions
An easing function has the form `double name(double t)`, where t is the part of the time that has passed, from 0 to 1. It returns the part of the change that has been made. You can write your own.

* `ease_linear`: evenly.
* `ease_in_quad`, `ease_in_cubic`, `ease_in_sine`, `ease_in_expo`: start slowly. Sine is the gentlest, expo the strongest.
* `ease_in_back`: moves back a little before it starts.
* `ease_in_elastic`, `ease_in_bounce`: swing or bounce before they start.

Replace `in` with `out` to have the same effect at the end instead. All of them except elastic and bounce also exist with `in_out`, for both.

## Remarks
A `sound` can already fade by itself, see `sound::set_fade`. A tween is useful for everything else, for other curves, or if you need to know the present value.
