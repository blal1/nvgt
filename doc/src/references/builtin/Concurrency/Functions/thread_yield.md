# thread_yield
Yields CPU to other threads.

`void thread_yield();`

## Remarks:
This is a little bit like executing `wait(0);` except that it doesn't check the window for events, and there is absolutely no sleeping. It will temporarily yield code execution to the next scheduled thread that is of the same or higher priority as the one that called this function.

Don't confuse this with yield(), which switches between coroutines.

## Example:
```NVGT
atomic_int ready = 0;

void worker(dictionary@ args) {
	wait(50); // Prepare something.
	ready = 1;
}

void main() {
	thread t;
	t.start(worker);
	while (ready == 0) thread_yield(); // Only for very short waits, as this keeps a processor core busy.
	t.join();
	alert("Thread", "The other thread is ready.");
}
```
