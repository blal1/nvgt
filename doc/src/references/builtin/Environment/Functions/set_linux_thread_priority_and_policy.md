# set_linux_thread_priority_and_policy
Sets both the priority and scheduling policy of a thread on Linux systems.

`bool set_linux_thread_priority_and_policy(int64 thread_id, int priority, int policy);`

## Arguments:
* int64 thread_id: the operating system thread ID.
* int priority: the new priority value.
* int policy: the scheduling policy (e.g., SCHED_OTHER, SCHED_FIFO, SCHED_RR on Linux).

## Returns:
bool: true if the priority and policy were set successfully, false otherwise.

## Remarks:
This function only has an effect on Linux systems. On other platforms, it returns false without doing anything.

Different scheduling policies have different priority ranges and behaviors:
* SCHED_OTHER (0): Standard time-sharing policy, priority is typically 0
* SCHED_FIFO (1): First-in-first-out real-time policy
* SCHED_RR (2): Round-robin real-time policy

Real-time scheduling policies require elevated permissions (typically root or CAP_SYS_NICE capability).

## Example:
```NVGT
void main() {
	uint tid = thread_current_id();
	
	// Try to set standard scheduling with default priority
	set_linux_thread_priority_and_policy(tid, 0, 0);  // SCHED_OTHER
}
```
