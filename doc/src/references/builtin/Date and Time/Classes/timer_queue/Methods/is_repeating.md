# is_repeating
Check if a timer is set to repeat.

`bool timer_queue::is_repeating(const string&in timer_id) const;`

## Arguments:
* const string&in timer_id: the ID of the timer to check.

## Returns:
bool: true if the timer repeats, false if it fires only once or doesn't exist.

## Example:
```NVGT
timer_queue timers;

void main() {
	timers.set("once", @callback, 1000, false);
	timers.set("repeat", @callback, 1000, true);
	
	alert("Once repeating", timers.is_repeating("once") ? "yes" : "no");
	alert("Repeat repeating", timers.is_repeating("repeat") ? "yes" : "no");
}

uint callback(string id, string data) { return 0; }
```
