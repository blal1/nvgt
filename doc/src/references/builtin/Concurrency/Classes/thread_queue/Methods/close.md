# close
Accept no more values, and make the threads that wait for them stop.

`void thread_queue::close();`

## Remarks:
Values that are already in the queue can still be received. Once it is empty, wait_dequeue returns false at once, so a thread that calls it in a loop finishes its work and then ends. Call clear as well if the remaining values do not matter.

A closed queue cannot be opened again.
