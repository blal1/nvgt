# failures
A log of timers that could not be started.

`const string timer_queue::failures;`

## Remarks:
Text is added to this string if the engine is unable to prepare the callback of a timer for execution, which practically never happens. The timer in question is removed.

An exception that is thrown within a callback is not recorded here. It ends the callback silently and the timer is removed from the queue. If one of your timers disappears without a reason, put the contents of its callback into a try/catch block, as in the example.

The example copies the ID into a variable before the try block for a reason. In current versions of NVGT, the program crashes if a catch block uses a string or another object that the function received by value, and that is how a timer callback receives its arguments.

## Example:
```NVGT
timer_queue timers;
uint on_timer(string id, string data) {
	string name = id; // See the remarks.
	try {
		string[] items;
		items[3] = "This index doesn't exist.";
	} catch {
		alert("Error in timer " + name, get_exception_info());
	}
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
