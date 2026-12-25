# size
Get the number of values in the queue.

`uint thread_queue::size() const;`

## Returns:
uint: the number of values that have not been received yet.

## Remarks:
Other threads can change this at any moment. Do not rely on it to decide if dequeue will succeed, use the value that dequeue returns.
