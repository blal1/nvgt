# set
Causes an event to become signaled, waking up any threads waiting for this condition.

`void set();`

## Remarks:
If no thread is waiting at the time, the event stays signaled, so the next call to wait() or try_wait() returns at once. With THREAD_EVENT_AUTO_RESET, one waiting thread is released for each signal, and calling this several times before a thread wakes up counts only once. With THREAD_EVENT_MANUAL_RESET, all waiting threads are released, and so is any thread that waits later, until reset() is called.

See thread_event for an example.
