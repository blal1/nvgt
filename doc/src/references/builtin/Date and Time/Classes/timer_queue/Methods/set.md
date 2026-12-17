# set
Create or update a timer in the queue.

1. `void timer_queue::set(const string&in timer_id, timer_callback@ callback, const string&in callback_data, uint64 milliseconds, bool repeating = false);`
2. `void timer_queue::set(const string&in timer_id, timer_callback@ callback, uint64 milliseconds, bool repeating = false);`

## Arguments:
* const string&in timer_id: the unique identifier for this timer.
* timer_callback@ callback: the function to call when the timer fires.
* const string&in callback_data: optional data passed to the callback (overload 1 only).
* uint64 milliseconds: the time until the timer fires.
* bool repeating: if true, the timer repeats automatically.

## Remarks:
If a timer with the given ID already exists, it is replaced with the new settings. The timer starts counting from the moment `set()` is called.

The callback function must match the signature:
```
uint timer_callback(string timer_id, string user_data);
```

## Example:
```NVGT
timer_queue timers;

uint my_callback(string id, string data) {
	alert("Timer " + id, data);
	return 0;
}

void main() {
	// Timer with data
	timers.set("timer1", @my_callback, "Custom data", 1000, false);
	
	// Timer without data
	timers.set("timer2", @my_callback, 2000, true);
}
```
