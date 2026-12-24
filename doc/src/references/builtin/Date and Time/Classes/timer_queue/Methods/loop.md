# loop
Advance the queue and call the functions of all timers that are due.

`bool timer_queue::loop(int max_timers = 0, int max_catchup_milliseconds = 100);`

## Arguments:
* int max_timers = 0: the maximum number of callbacks to execute in this call, or 0 for no limit.
* int max_catchup_milliseconds = 100: the maximum number of milliseconds by which one call can advance the queue.

## Returns:
bool: true if all callbacks that are due within the time advanced have been executed, false if max_timers was reached first.

## Remarks:
Call this method regularly, usually in your main game loop. No callback is ever executed otherwise.

If it returns false, the remaining callbacks are executed by the following calls. The queue doesn't advance any further until that is done. You can simply carry on with your loop.

The second argument matters after a pause. If `loop()` wasn't called for a second, a single call advances the queue by only 100 milliseconds. The rest of the time is not lost, the following calls advance by up to 100 milliseconds each until the queue has caught up. During that phase the timers run faster than usual. Call `flush()` after a long pause if you would rather skip that time. The value should be larger than the time between two iterations of your loop, or the queue falls behind permanently.

## Example:
```NVGT
timer_queue timers;
uint on_second(string id, string data) {
	screen_reader_speak("Another second", true);
	return 0;
}
void main() {
	show_window("Press escape to exit");
	timers.set("second", on_second, 1000, true);
	while (!key_pressed(KEY_ESCAPE)) {
		timers.loop(10); // At most 10 callbacks per iteration.
		wait(5);
	}
}
```
