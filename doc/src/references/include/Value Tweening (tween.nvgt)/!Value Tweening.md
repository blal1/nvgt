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
* `tween_callback@ on_update`, `tween_callback@ on_finish`: called by `update()`. The signature is `funcdef void tween_callback(tween@ t);`. The last value is always passed to `on_update` before `on_finish` is called.
* `dictionary user`: free storage for your own data, such as the sound that a callback should change.

## tween_group
Updates any number of tweens and forgets those that have finished.

* `tween@ add(tween@ t);` Adds a tween and returns it.
* `bool remove(tween@ t);` Removes a tween. Returns false if it isn't in the group.
* `void update();` Call this in your main loop.
* `void pause();`, `void resume();` and `void clear();` affect all tweens of the group.
* `uint size` (read-only): the number of tweens.

## Easing functions
`funcdef double easing_function(double t);`

The argument t is the part of the time that has passed, from 0 to 1. The function returns the part of the change that has been made. You can write your own.

All of the following have this signature, such as `double ease_in_quad(double t);`. The effect of those with `in` is at the start, of those with `out` at the end, and of those with `in_out` at both.

* `ease_linear`: evenly.
* `ease_in_sine`, `ease_out_sine`, `ease_in_out_sine`: start or end slowly, in the gentlest way.
* `ease_in_quad`, `ease_out_quad`, `ease_in_out_quad`: the same, somewhat stronger.
* `ease_in_cubic`, `ease_out_cubic`, `ease_in_out_cubic`: stronger again.
* `ease_in_expo`, `ease_out_expo`, `ease_in_out_expo`: the strongest, with almost no change at first or at the end.
* `ease_in_back`, `ease_out_back`, `ease_in_out_back`: move back a little before they start, or go a little too far and return.
* `ease_in_elastic`, `ease_out_elastic`: swing before they start, or around the end.
* `ease_in_bounce`, `ease_out_bounce`: bounce before they start, or at the end like a ball that falls down.

## Remarks
A `sound` can already fade by itself, see `sound::set_fade`. A tween is useful for everything else, for other curves, or if you need to know the present value.
