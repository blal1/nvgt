# elapsed
Meant to return how long ago a timer was scheduled, but the value it currently returns is not usable directly.

`uint64 timer_queue::elapsed(const string&in timer_id) const;`

## Arguments:
* const string&in timer_id: the ID of the timer to query.

## Returns:
uint64: see the remarks, or 0 if the timer doesn't exist.

## Remarks:
In current versions of NVGT this method subtracts the time at which the timer will fire from the present time, instead of the time at which it was scheduled. For a timer that hasn't fired yet the result is negative, and because the return type is unsigned it appears as a very large number.

Converted to a signed integer, the value is the negative number of milliseconds that remain, as of the last call to `loop()`. The time that has elapsed can be calculated from this by adding the timeout, as the example shows. This only works while the timer is waiting for its usual timeout, and not for a delay that was returned by the callback.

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
	int64 remaining = -int64(timers.elapsed("test"));
	int64 elapsed = int64(timers.timeout("test")) - remaining;
	alert("Timer", elapsed + " ms elapsed, " + remaining + " ms remaining");
}
```
