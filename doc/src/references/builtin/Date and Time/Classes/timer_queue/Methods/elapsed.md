# elapsed
Get the time elapsed since a timer was last scheduled.

`uint64 timer_queue::elapsed(const string&in timer_id) const;`

## Arguments:
* const string&in timer_id: the ID of the timer to query.

## Returns:
uint64: the number of milliseconds elapsed since the timer was scheduled, or 0 if the timer doesn't exist.

## Remarks:
This returns how long the timer has been running since it was created, restarted, or last fired (for repeating timers).

## Example:
```NVGT
timer_queue timers;

void main() {
	timers.set("test", @callback, 5000, false);
	
	while (!key_pressed(KEY_ESCAPE)) {
		uint64 e = timers.elapsed("test");
		screen_reader_speak("Elapsed: " + e + " ms", true);
		wait(1000);
		timers.loop();
	}
}

uint callback(string id, string data) { return 0; }
```
