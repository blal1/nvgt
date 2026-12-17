# set_timeout
Change a timer's timeout and repeating settings.

`bool timer_queue::set_timeout(const string&in timer_id, uint64 milliseconds, bool repeating = false);`

## Arguments:
* const string&in timer_id: the ID of the timer to modify.
* uint64 milliseconds: the new timeout value.
* bool repeating: whether the timer should repeat.

## Returns:
bool: true if the timer was found and modified, false if no timer with that ID exists.

## Remarks:
This changes the timer's settings without replacing its callback or data. If milliseconds is greater than 0 or repeating is true, the timer is rescheduled immediately.

## Example:
```NVGT
timer_queue timers;

uint callback(string id, string data) {
	screen_reader_speak("Timer fired", true);
	return 0;
}

void main() {
	timers.set("adaptive", @callback, 1000, true);
	
	// Later, speed up the timer
	timers.set_timeout("adaptive", 500, true);
	
	// Or slow it down
	timers.set_timeout("adaptive", 2000, true);
}
```
