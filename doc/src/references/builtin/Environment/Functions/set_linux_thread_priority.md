# set_linux_thread_priority
Sets the priority of a thread on Linux systems.

`bool set_linux_thread_priority(int64 thread_id, int priority);`

## Arguments:
* int64 thread_id: the operating system thread ID.
* int priority: the new priority value. This is a nice value, from -20 for the highest priority to 19 for the lowest. The default is 0.

## Returns:
bool: true if the priority was set successfully, false otherwise.

## Remarks:
This function only has an effect on Linux systems. On other platforms, it returns false without doing anything.

Thread priorities affect how the operating system schedules CPU time between threads. Any program can lower the priority of a thread, but raising it above the default usually requires special permissions, and the function returns false without them.

For a thread that you create yourself, the priority property of the thread class works on every platform.

## Example:
```NVGT
void main() {
	uint tid = thread_current_id();

	// Try to set normal priority (nice value 0)
	if (set_linux_thread_priority(tid, 0)) {
		screen_reader_speak("Thread priority set successfully", true);
	}
}
```
