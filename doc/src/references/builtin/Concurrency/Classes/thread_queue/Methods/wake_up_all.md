# wake_up_all
Make all waits for this queue end at once.

`void thread_queue::wake_up_all();`

## Remarks:
Every wait_dequeue that is waiting at this moment returns false. A thread that begins to wait right afterwards is not affected, so this is not a safe way to end a thread. Use close for that. This method is for making threads check something else, such as changed settings.
