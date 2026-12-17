# reset
Delete all timers from the queue.

`void timer_queue::reset();`

## Remarks:
This removes all timers from the queue. After calling reset(), the queue will be empty and no timer callbacks will be executed.

## Example:
```NVGT
timer_queue timers;

void main() {
	timers.set("timer1", @callback, 1000, true);
	timers.set("timer2", @callback, 2000, true);
	
	alert("Timer count", timers.size());
	
	timers.reset();
	
	alert("Timer count after reset", timers.size());
}

uint callback(string id, string data) { return 0; }
```
