# dequeue
Take the next value out of the queue without waiting.

`bool thread_queue::dequeue(T&out value);`

## Arguments:
* T&out value: receives the value. If there is none, it gets the default value of its type, such as an empty string, 0 or null. Pass void to throw a value away.

## Returns:
bool: true if there was a value, or false if the queue is empty.

## Remarks:
This is the method to use in a game loop. As the queue may hold several values, call it in a loop such as `while (messages.dequeue(message))`.
