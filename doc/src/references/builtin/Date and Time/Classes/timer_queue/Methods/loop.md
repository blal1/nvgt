# loop
Process pending timer events.

`bool timer_queue::loop(int max_timers = 0, int max_catchup_milliseconds = 100);`

## Arguments:
* int max_timers: maximum number of timer callbacks to execute this call (0 for unlimited).
* int max_catchup_milliseconds: maximum time to catch up if the loop hasn't been called recently.

## Returns:
bool: true if all pending events were processed, false if more events are waiting.

## Remarks:
This method must be called regularly (typically in your main game loop) to process timer events. Without calling loop(), no timer callbacks will be executed.

The max_timers parameter prevents a large number of timers from causing frame lag by limiting how many fire per loop call.

The max_catchup_milliseconds parameter prevents a sudden burst of timer events if the loop wasn't called for a long time (e.g., during a loading screen). Events older than this limit are processed as if they happened at the limit.

If loop() returns false, there are more events waiting and you may want to call it again, though typically you'd just wait for the next iteration of your main loop.

## Example:
```NVGT
timer_queue timers;

void main() {
	// Set up timers...
	
	while (!key_pressed(KEY_ESCAPE)) {
		// Process up to 10 timers per frame, max 100ms catchup
		timers.loop(10, 100);
		wait(10);
	}
}
```
