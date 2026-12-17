# failures
Contains error messages from failed timer callbacks.

`const string failures { get; }`

## Remarks:
If a timer callback fails to execute (for example, due to an exception or inability to prepare the script context), information about the failure is appended to this string.

This property is useful for debugging timer problems. Check it periodically if you suspect timer callbacks are not executing.

## Example:
```NVGT
timer_queue timers;

void main() {
	// Set up timers...
	
	while (true) {
		timers.loop();
		
		if (timers.failures.length() > 0) {
			alert("Timer failures", timers.failures);
		}
		
		wait(10);
	}
}
```
