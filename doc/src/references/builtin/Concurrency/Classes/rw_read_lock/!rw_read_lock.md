# rw_read_lock
A scoped lock guard that acquires a read lock on an `rw_lock` for the duration of its lifetime.

```nvgt
rw_read_lock(rw_lock@ target);
```

## Arguments:
* rw_lock@ target: the read-write lock to acquire for reading.

## Remarks:
When an `rw_read_lock` is constructed, it immediately acquires a read lock on the specified `rw_lock`. When the `rw_read_lock` goes out of scope and is destroyed, it automatically releases the read lock.

This class provides RAII (Resource Acquisition Is Initialization) style locking, ensuring that locks are always released even if exceptions occur or if you have multiple return paths in a function.

Multiple threads can hold read locks simultaneously, but a write lock is exclusive.

## Example:
```nvgt
rw_lock@ data_lock = rw_lock();
string shared_data = "initial";

void reader_function() {
	// Acquire read lock - automatically released when function exits
	rw_read_lock guard(data_lock);
	
	// Safe to read shared_data here
	screen_reader_speak("Data is: " + shared_data, true);
	
	// Lock is automatically released when guard goes out of scope
}

void writer_function() {
	// Use rw_write_lock for exclusive access when writing
	rw_write_lock guard(data_lock);
	shared_data = "modified";
}
```
