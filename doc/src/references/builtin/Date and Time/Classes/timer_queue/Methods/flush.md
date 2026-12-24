# flush
Skip the time that has passed since the last call to loop(), and free the memory of timers that were deleted.

`void timer_queue::flush();`

## Remarks:
A timer_queue advances its own clock when `loop()` is called. If your program did something else for a while, such as loading sounds or showing a menu, the next calls to `loop()` make up for the time that has passed in between. Call `flush()` right before you continue to discard that time, so that all timers carry on where they had stopped.

For the same reason, call `flush()` before you set timers if `loop()` hasn't been called recently. New timers are measured from the queue's own clock. If that clock is behind by 50 milliseconds, a new timer with a timeout of 40 fires on the very next `loop()`.

Freeing deleted timers also happens in `loop()`, so there is no need to call this method for that alone.

## Example:
```NVGT
timer_queue timers;
uint on_event(string id, string data) {
	alert("Event", "This happens 40 milliseconds after the game has loaded.");
	return 0;
}
void main() {
	wait(500); // Imagine that the game loads its sounds here.
	timers.flush(); // Without this, the event would fire at once.
	timers.set("event", on_event, 40);
	while (timers.exists("event")) {
		timers.loop();
		wait(5);
	}
}
```
