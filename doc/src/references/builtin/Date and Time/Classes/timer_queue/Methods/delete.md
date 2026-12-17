# delete
Remove a timer from the queue.

`bool timer_queue::delete(const string&in timer_id);`

## Arguments:
* const string&in timer_id: the ID of the timer to remove.

## Returns:
bool: true if the timer was found and removed, false if no timer with that ID exists.

## Remarks:
After deletion, the timer's callback will no longer be called. If the timer was currently executing its callback when delete was called, it will finish but not reschedule.

## Example:
```NVGT
timer_queue timers;

uint my_callback(string id, string data) {
	screen_reader_speak("Timer fired", true);
	return 0;
}

void main() {
	timers.set("my_timer", @my_callback, 1000, true);
	
	// Later, cancel the timer
	if (timers.delete("my_timer"))
		alert("Deleted", "Timer was removed");
}
```
