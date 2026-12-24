# failures
A log of the errors that happened in the callbacks of timers.

`const string timer_queue::failures;`

## Remarks:
When a callback throws an exception that it doesn't catch, no error is shown to the user. The callback ends, the timer is removed from the queue, and a line is added to this string with the ID of the timer, the text of the exception, and the function and line where it happened. Text is also added if a callback could not be started at all, which practically never happens.

The string is empty as long as nothing has gone wrong. Nothing is ever removed from it, so remember its length if you want to know whether something new has been added. Showing or logging it while you develop your game makes mistakes in callbacks much easier to find.

## Example:
```NVGT
timer_queue timers;
uint on_timer(string id, string data) {
	string[] items;
	items[3] = "This index doesn't exist.";
	return 0;
}
void main() {
	timers.set("faulty", on_timer, 10);
	while (timers.exists("faulty")) {
		timers.loop();
		wait(5);
	}
	alert("Failures", timers.failures.empty() ? "none recorded" : timers.failures);
}
```
