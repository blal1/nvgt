# list_timers
Get an array of all timer IDs in the queue.

`string[]@ timer_queue::list_timers();`

## Returns:
string[]@: a handle to an array containing the IDs of all timers in the queue.

## Example:
```NVGT
timer_queue timers;

void main() {
	timers.set("timer_a", @callback, 1000, true);
	timers.set("timer_b", @callback, 2000, true);
	timers.set("timer_c", @callback, 3000, false);
	
	string[]@ ids = timers.list_timers();
	for (uint i = 0; i < ids.length(); i++) {
		alert("Timer " + i, ids[i]);
	}
}

uint callback(string id, string data) { return 0; }
```
