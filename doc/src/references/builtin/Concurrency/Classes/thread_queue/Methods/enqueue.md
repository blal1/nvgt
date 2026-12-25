# enqueue
Add a value to the queue and wake up a thread that waits for one.

`bool thread_queue::enqueue(const T&in value, int priority = 0);`

## Arguments:
* const T&in value: the value to add.
* int priority = 0: values with a higher priority are received before all others, no matter when they were added. It can be negative.

## Returns:
bool: true if the value was added, or false if the queue is closed.

## Remarks:
This never waits, and the queue has no maximum size. If values can be added faster than they are used, such as when they come from a network, check the size() of the queue first.
