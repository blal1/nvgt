# exists
Check if a timer with the given ID exists in the queue.

`bool timer_queue::exists(const string&in timer_id) const;`

## Arguments:
* const string&in timer_id: the ID of the timer to check.

## Returns:
bool: true if a timer with that ID exists, false otherwise.

## Example:
```NVGT
timer_queue timers;

void main() {
	timers.set("my_timer", @my_callback, 1000);
	
	if (timers.exists("my_timer"))
		alert("Status", "Timer exists");
	
	if (!timers.exists("other_timer"))
		alert("Status", "Other timer does not exist");
}

uint my_callback(string id, string data) { return 0; }
```
