# rw_write_lock
A scoped lock guard that acquires a write lock on an `rw_lock` for the duration of its lifetime.

```nvgt
rw_write_lock(rw_lock@ target);
```

## Arguments:
* rw_lock@ target: the read-write lock to acquire for writing.

## Remarks:
When an `rw_write_lock` is constructed, it immediately acquires a write (exclusive) lock on the specified `rw_lock`. When the `rw_write_lock` goes out of scope and is destroyed, it automatically releases the lock.

This class provides RAII (Resource Acquisition Is Initialization) style locking, ensuring that locks are always released even if exceptions occur or if you have multiple return paths in a function.

A write lock is exclusive - no other readers or writers can hold the lock while a write lock is active.

## Example:
```nvgt
rw_lock@ config_lock = rw_lock();
dictionary@ config = dictionary();

void update_config(string key, string value) {
	// Acquire exclusive write lock
	rw_write_lock guard(config_lock);
	
	// Safe to modify config here
	config.set(key, value);
	
	// Lock is automatically released when guard goes out of scope
}

void read_config(string key, string &out value) {
	// Use rw_read_lock for read-only access (allows concurrent readers)
	rw_read_lock guard(config_lock);
	config.get(key, value);
}
```
