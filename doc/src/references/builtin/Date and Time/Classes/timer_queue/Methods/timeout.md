# timeout
Get a timer's timeout value.

`uint64 timer_queue::timeout(const string&in timer_id) const;`

## Arguments:
* const string&in timer_id: the ID of the timer to query.

## Returns:
uint64: the timer's timeout in milliseconds, or 0 if the timer doesn't exist.

## Remarks:
This returns the interval at which the timer is set to fire.

## Example:
```NVGT
timer_queue timers;

void main() {
	timers.set("fast", @callback, 100, true);
	timers.set("slow", @callback, 5000, true);
	
	alert("Fast timer timeout", timers.timeout("fast") + " ms");
	alert("Slow timer timeout", timers.timeout("slow") + " ms");
}

uint callback(string id, string data) { return 0; }
```
