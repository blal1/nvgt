# Timed Actions (timed_action.nvgt)

This include provides the `timed_action` class, which combines a timer with an interval. It answers the question "is it time yet?" for things that repeat, such as an enemy that takes a step every 400 milliseconds, and for things that need a pause in between, such as a weapon that takes a moment to reload.

**Important:** This include is not among the ones shipped in the include directory of NVGT. It is located at `extra/includes/timed_action.nvgt` in NVGT's source repository. Copy the file to the folder of your project, and the examples on this page will work as they are.

## timed_action
Create an object with an interval, which starts counting immediately.

`timed_action(int64 interval);`

### Arguments:
* int64 interval: the interval in milliseconds.

### Remarks:
The object doesn't call anything by itself. Ask it in your main loop, using `trigger()` for something that should happen regularly, or `check()` together with `restart()` for something that depends on another condition as well, such as a key.

The first time the interval has passed is one interval after the object was created. A weapon with a reload time can therefore not be fired right at the start.

## Methods
* `bool trigger();` Returns true and starts over if the interval has passed, otherwise returns false. After a delay longer than several intervals it returns true only once, so missed repetitions aren't made up for.
* `bool check();` Returns true if the interval has passed. It doesn't start over, so it continues to return true until you call `restart()` or `trigger()`.
* `void restart();` Starts counting from 0 again.
* `void set_interval(int64 i, bool restart_timer = true);` Changes the interval. Unless `restart_timer` is false, this also starts over.
* `int64 get_elapsed();` Returns the number of milliseconds since the last start.

## Properties
* `int64 interval;` The interval in milliseconds. Changing it directly doesn't start over.
* `timer t;` The underlying timer. You can pause and resume it, for instance while your game is paused.

## Example

```NVGT
#include "speech.nvgt"
#include "timed_action.nvgt"

void main() {
	timed_action enemy_step(1500); // The enemy walks by itself.
	timed_action reload(800); // The player has to wait between shots.
	int distance = 10;
	show_window("Timed actions");
	speak("An enemy approaches. Press space to shoot.");
	while (distance > 0) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) return;
		if (enemy_step.trigger()) {
			distance--;
			speak(distance + " steps away");
		}
		if (key_pressed(KEY_SPACE)) {
			if (reload.check()) {
				reload.restart();
				distance += 2;
				speak("Hit! The enemy stumbles back.");
			} else speak("Still reloading.");
		}
	}
	alert("Game over", "The enemy has reached you.");
}
```
