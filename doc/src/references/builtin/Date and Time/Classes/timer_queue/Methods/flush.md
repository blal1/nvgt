# flush
Clean up completed timer resources.

`void timer_queue::flush();`

## Remarks:
This method cleans up internal resources from timers that have been deleted or have finished executing. It is called automatically by `loop()`, so you typically don't need to call it directly.

You might call flush() manually if you're deleting many timers outside of the normal loop cycle and want to free their resources immediately.

## Example:
```NVGT
timer_queue timers;

void main() {
	// Delete a bunch of timers
	for (int i = 0; i < 100; i++)
		timers.delete("timer_" + i);
	
	// Clean up immediately
	timers.flush();
}
```
