# rw_lock methods
These are the methods of the rw_lock class.

* `void read_lock();`: acquires the lock for reading, first waiting until no other thread holds it for writing.
* `bool try_read_lock();`: acquires the lock for reading without waiting. Returns true on success, or false if another thread holds it for writing.
* `void write_lock();`: acquires the lock for writing, first waiting until no other thread holds it at all.
* `bool try_write_lock();`: acquires the lock for writing without waiting. Returns true on success, or false if another thread holds it.
* `void unlock();`: releases the lock, whichever way it was acquired. Call it once for every successful lock.
