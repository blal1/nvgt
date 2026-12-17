# restart
Reset a timer's elapsed time to zero without changing its settings.

`bool timer_queue::restart(const string&in timer_id);`

## Arguments:
* const string&in timer_id: the ID of the timer to restart.

## Returns:
bool: true if the timer was found and restarted, false if no timer with that ID exists.

## Remarks:
This resets the timer's countdown to its original timeout value. The timer's callback, data, and repeating settings remain unchanged.

## Example:
```NVGT
timer_queue timers;

uint on_timeout(string id, string data) {
	alert("Timeout", "No activity!");
	return 0;
}

void main() {
	// Set up an inactivity timer
	timers.set("inactivity", @on_timeout, 5000, false);
	
	while (!key_pressed(KEY_ESCAPE)) {
		if (key_pressed(KEY_SPACE)) {
			// User did something, reset the timer
			timers.restart("inactivity");
		}
		timers.loop();
		wait(10);
	}
}
```
