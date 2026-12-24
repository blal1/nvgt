# unlock
Unlocks the mutex.

`void unlock();`

## Remarks:
Only call this from the thread that locked the mutex, once for every successful lock. Unlocking a mutex that the calling thread hasn't locked is a mistake, and what happens then depends on the operating system.
