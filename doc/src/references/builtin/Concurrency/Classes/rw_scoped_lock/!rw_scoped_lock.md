# rw_scoped_lock
A scoped lock guard that acquires either a read or write lock on an `rw_lock` based on a parameter.

```nvgt
rw_scoped_lock(rw_lock@ lock, bool write);
```

## Arguments:
* rw_lock@ lock: the read-write lock to acquire.
* bool write: if true, acquires a write (exclusive) lock; if false, acquires a read (shared) lock.

## Remarks:
This class provides a more flexible alternative to `rw_read_lock` and `rw_write_lock` when you need to decide at runtime whether to acquire a read or write lock.

When constructed, it immediately acquires the specified type of lock. When it goes out of scope and is destroyed, it automatically releases the lock.

For most cases where you know at compile time whether you need read or write access, prefer using `rw_read_lock` or `rw_write_lock` directly for clarity.

## Example:
```nvgt
rw_lock@ data_lock = rw_lock();
int shared_counter = 0;

void access_data(bool needs_write) {
	// Acquire the appropriate lock type based on the parameter
	rw_scoped_lock guard(data_lock, needs_write);
	
	if (needs_write) {
		shared_counter++;
	} else {
		screen_reader_speak("Counter is: " + shared_counter, true);
	}
	
	// Lock is automatically released when guard goes out of scope
}
```
