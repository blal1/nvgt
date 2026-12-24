# spinlock_mutex
A mutex that waits by checking again and again whether it has become free, instead of asking the operating system to wake the thread up.

`spinlock_mutex();`

## Remarks:
This has the same methods as mutex: `lock()`, `lock(uint milliseconds)`, `try_lock()`, `try_lock(uint milliseconds)` and `unlock()`. The class spinlock_mutex_lock does for it what mutex_lock does for a mutex, with the constructors `spinlock_mutex_lock(spinlock_mutex@ target)` and `spinlock_mutex_lock(spinlock_mutex@ target, uint milliseconds)` and the method `void unlock()`.

It is only a good choice when the lock is held for a very short time, such as for changing a couple of numbers, because a waiting thread keeps the processor busy. In most cases mutex is the better choice.

The same thread must not lock it twice without unlocking it in between, or it waits for itself forever.
