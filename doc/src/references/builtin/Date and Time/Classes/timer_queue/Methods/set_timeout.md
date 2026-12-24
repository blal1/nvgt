# set_timeout
Give an existing timer a new timeout, and start it over.

`bool timer_queue::set_timeout(const string&in timer_id, uint64 milliseconds, bool repeating = false);`

## Arguments:
* const string&in timer_id: the ID of the timer to change.
* uint64 milliseconds: the new timeout, which must be at least 1.
* bool repeating = false: whether the timer should repeat.

## Returns:
bool: true if the timer was changed, false if no timer with that ID exists.

## Remarks:
The function and the data of the timer stay the same. The timer counts from the beginning again, using the new timeout.

Note that repeating is false unless you pass true, so a repeating timer stops repeating if you leave the argument out.

Unlike `set()`, this method doesn't correct a timeout of 0. A repeating timer that is given one stops firing, and any other timer still fires once at the time that was set before. To cancel a timer, use `delete()`.

## Example:
```NVGT
timer_queue timers;
int beats = 0;
uint on_beat(string id, string data) {
	beats++;
	if (beats == 5) timers.set_timeout(id, 200, true); // Speed up after five beats.
	screen_reader_speak("beat", true);
	return 0;
}
void main() {
	show_window("Press escape to exit");
	timers.set("beat", on_beat, 1000, true);
	while (!key_pressed(KEY_ESCAPE)) {
		timers.loop();
		wait(5);
	}
}
```
