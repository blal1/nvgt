# set
Create a timer, or replace the one that has the same ID.

1. `void timer_queue::set(const string&in timer_id, timer_callback@ callback, const string&in callback_data, uint64 milliseconds, bool repeating = false);`
2. `void timer_queue::set(const string&in timer_id, timer_callback@ callback, uint64 milliseconds, bool repeating = false);`

## Arguments:
* const string&in timer_id: the ID of the timer.
* timer_callback@ callback: the function to call when the timer fires.
* const string&in callback_data (1): a string to pass to the function. It is empty in the second version.
* uint64 milliseconds: the time until the timer fires. The minimum is 1.
* bool repeating = false: whether the timer keeps firing at this interval.

## Remarks:
See the main page of the timer_queue class for the signature of the function and the meaning of its return value.

The time is measured from the last call to `loop()` or `flush()`. In a game that calls `loop()` every few milliseconds the difference doesn't matter. If you set timers after something slow, such as loading, call `flush()` first.

The data lets several timers share one function. Pass the name of a sound, the ID of an enemy or anything else that tells the function what to work on.

## Example:
```NVGT
timer_queue timers;
uint on_door(string id, string data) {
	alert(id, "The " + data + " opens.");
	return 0;
}
void main() {
	timers.set("door1", on_door, "wooden door", 500);
	timers.set("door2", on_door, "iron gate", 1500);
	while (timers.size() > 0) {
		timers.loop();
		wait(5);
	}
	alert("Done", "Both timers have fired and were removed from the queue.");
}
```
