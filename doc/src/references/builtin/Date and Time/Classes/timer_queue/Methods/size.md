# size
Get the number of timers in the queue.

`uint timer_queue::size() const;`

## Returns:
uint: the number of active timers.

## Example:
```NVGT
timer_queue timers;

void main() {
	alert("Initial size", timers.size());
	
	timers.set("timer1", @callback, 1000, true);
	timers.set("timer2", @callback, 2000, true);
	
	alert("After adding 2", timers.size());
	
	timers.delete("timer1");
	
	alert("After deleting 1", timers.size());
}

uint callback(string id, string data) { return 0; }
```
