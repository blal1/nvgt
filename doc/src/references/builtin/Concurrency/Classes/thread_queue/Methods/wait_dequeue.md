# wait_dequeue
Take the next value out of the queue, waiting for one if it is empty.

1. `bool thread_queue::wait_dequeue(T&out value);`
2. `bool thread_queue::wait_dequeue(T&out value, uint ms);`

## Arguments:
* T&out value: receives the value. If there is none, it gets the default value of its type, such as an empty string, 0 or null. Pass void to throw a value away.
* uint ms (2): the longest time to wait in milliseconds.

## Returns:
bool: true if there was a value. False if the time is over, if the queue is empty and closed, or if wake_up_all was called during the wait.

## Remarks:
The first version waits without a limit.

If several threads wait, each value wakes up one of them, beginning with the one that has waited longest.

On the main thread, windows and keys do not work during the wait. Use dequeue there, or a very short time.
