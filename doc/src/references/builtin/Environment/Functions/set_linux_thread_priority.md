# set_linux_thread_priority
Sets the priority of a thread on Linux systems.

`bool set_linux_thread_priority(int64 thread_id, int priority);`

## Arguments:
* int64 thread_id: the operating system thread ID.
* int priority: the new priority value. Higher values typically mean lower priority (nice values range from -20 to 19 on Linux).

## Returns:
bool: true if the priority was set successfully, false otherwise.

## Remarks:
This function only has an effect on Linux systems. On other platforms, it returns false without doing anything.

Thread priorities affect how the operating system schedules CPU time between threads. Setting thread priorities requires appropriate system permissions.

## Example:
```nvgt
void main() {
	uint tid = thread_current_id();
	
	// Try to set normal priority (nice value 0)
	if (set_linux_thread_priority(tid, 0)) {
		screen_reader_speak("Thread priority set successfully", true);
	}
}
```
