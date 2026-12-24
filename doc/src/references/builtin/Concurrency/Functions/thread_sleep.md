# thread_sleep
Sleeps the thread it was called from, but can be interrupted.

`bool thread_sleep(uint ms);`

## Arguments:
* uint ms: the number of milliseconds to sleep the thread for.

## Returns:
bool: true if the thread slept for the full duration, false if it was interrupted by `thread.wake_up`.

## Remarks:
The thread can be interrupted only if it was started with the thread or thread_pool class. Anywhere else, such as on the main thread, this always sleeps for the full duration and returns true.

If wake_up() was called since the thread last slept, this returns false immediately.

On the main thread use wait() instead, which keeps the game window responsive.

## Example:
```NVGT
#pragma console
void worker(dictionary@ args) {
	for (int i = 1; i <= 100; i++) {
		if (!thread_sleep(1000)) { // False means that somebody called wake_up.
			println("Stopped early.");
			return;
		}
		println("Tick " + i);
	}
}

void main() {
	thread t;
	t.start(worker);
	wait(2500);
	t.wake_up(); // Don't wait for the rest of the second.
	t.join();
}
```
