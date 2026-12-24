# wake_up
Interrupts a thread_sleep() call in progress on the thread.

`void wake_up();`

## Remarks:
The interrupted thread_sleep() returns false. If the thread isn't sleeping at that moment, its next call to thread_sleep() returns immediately instead.

This has no effect on wait(), on locks or on events. See thread for an example.
