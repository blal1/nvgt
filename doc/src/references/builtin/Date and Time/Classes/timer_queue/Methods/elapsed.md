# elapsed
Get how long a timer has been counting.

`uint64 timer_queue::elapsed(const string&in timer_id) const;`

## Arguments:
* const string&in timer_id: the ID of the timer to query.

## Returns:
uint64: the number of milliseconds since the timer was set, was restarted, or last fired, or 0 if the timer doesn't exist.

## Remarks:
The time is the queue's own, which only advances when you call `loop()`. Several calls to this method between two calls to `loop()` give the same result.

To find out how much time is left, subtract the result from the timeout, as the example shows. This doesn't work for a delay that was returned by the callback, because `timeout()` still returns the usual one.

## Example:
```NVGT
timer_queue timers;
uint callback(string id, string data) {
	return 0;
}
void main() {
	timers.set("test", callback, 5000);
	timers.loop();
	wait(50);
	timers.loop();
	uint64 elapsed = timers.elapsed("test");
	uint64 remaining = timers.timeout("test") - elapsed;
	alert("Timer", elapsed + " ms elapsed, " + remaining + " ms remaining");
}
```
