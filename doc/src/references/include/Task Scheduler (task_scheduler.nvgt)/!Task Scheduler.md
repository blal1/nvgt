# Task Scheduler (task_scheduler.nvgt)
This include runs functions later, repeatedly, or once a condition is met, and can chain, wait for and cancel them. It replaces a collection of timers in the main loop. Everything runs on the main thread when you call `update()`, so unlike with `async` and threads, tasks can use every part of the engine and need no locks.

## Example
```NVGT
#include "task_scheduler.nvgt"

void count(scheduled_task@ task) { println("" + (4 - task.runs)); }
void start(scheduled_task@ task) { println("Go!"); }

void main() {
	task_scheduler tasks;
	scheduled_task@ race = tasks.repeat(count, 500, 3).then(start, 500);
	while (race.active) {
		wait(5);
		tasks.update();
	}
}
```

## task_scheduler
### Methods
* `void update();` Call this in your main loop. It runs all tasks that are due, in the order of their times.
* `scheduled_task@ run(task_callback@ callback, uint64 delay = 0);` Runs a function once after a number of milliseconds.
* `scheduled_task@ repeat(task_callback@ callback, uint64 interval, int times = -1);` Runs a function repeatedly, for the first time after one interval. It has no end if times is -1.
* `scheduled_task@ when(task_condition@ condition, task_callback@ callback = null);` Asks the condition in every update and runs the function once it has returned true.
* `bool wait_for(scheduled_task@ task, uint64 timeout = 0);` Calls `wait` and `update` until a task has ended. Returns true if it finished, or false if it was cancelled or the timeout in milliseconds is over, where 0 means none. Don't call it without a timeout while the scheduler is paused, as the task would never end.
* `void cancel_all();` Cancels all tasks.
* `void pause();` and `void resume();` stop and continue the time of all tasks, for example while a menu is open.

### Properties
* `uint size` (read-only): the number of tasks that have been started and not ended.
* `bool paused` (read-only).

## scheduled_task
Tasks are created by the methods of the scheduler.

### Methods
* `scheduled_task@ then(task_callback@ callback, uint64 delay = 0);`
* `scheduled_task@ then_repeat(task_callback@ callback, uint64 interval, int times = -1);`
* `scheduled_task@ then_when(task_condition@ condition, task_callback@ callback = null);` These three add a task that starts once this one has finished, and return the new task. If this one has already finished, the new task starts at once, and if it was cancelled, so is the new task.
* `void cancel();` Stops the task. Everything that was to follow it is cancelled too.
* `void finish();` Ends a repeating task normally, so that the tasks that follow it start.

### Properties
* `task_state state` (read-only): `TASK_WAITING`, `TASK_FINISHED` or `TASK_CANCELLED`.
* `bool active` (read-only): true until the task has finished or was cancelled.
* `uint runs` (read-only): how often the function has been called, including the present call.
* `dictionary user`: free storage for your own data.

## Callbacks
* `funcdef void task_callback(scheduled_task@ task);`
* `funcdef bool task_condition(scheduled_task@ task);`

## Remarks
Each function runs at most once per update. If a repeating task is more than an interval late, for example because the game was busy, the missed runs are left out.

A task started by a callback runs in the next update at the earliest.

If a callback throws an exception, its task is cancelled and `update()` throws it again. Other tasks that were due run in the next update.
