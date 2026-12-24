# ticks_to_next_event
Get the time until the next timer fires.

`uint64 timer_queue::ticks_to_next_event(uint64 max = 100) const;`

## Arguments:
* uint64 max = 100: the maximum value to return if no timer is due soon.

## Returns:
uint64: the number of milliseconds until the next timer fires, or max if no timer will fire within that time.

## Remarks:
This method is useful for optimizing your main loop's wait time. Instead of always waiting a fixed amount, you can wait exactly until the next timer event.

## Example:
```NVGT
timer_queue timers;

void main() {
	timers.set("timer", @callback, 5000, true);
	
	while (!key_pressed(KEY_ESCAPE)) {
		timers.loop();
		
		// Wait only as long as needed
		uint64 wait_time = timers.ticks_to_next_event(100);
		wait(wait_time);
	}
}

uint callback(string id, string data) {
	screen_reader_speak("Timer fired", true);
	return 0;
}
```
