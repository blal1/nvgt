# fast_mutex
A mutex that is cheaper to lock than the mutex class, but which the same thread must not lock twice.

`fast_mutex();`

## Remarks:
This has the same methods as mutex: `lock()`, `lock(uint milliseconds)`, `try_lock()`, `try_lock(uint milliseconds)` and `unlock()`.

The difference is what happens when a thread that already holds the lock locks it again, for example because a function that locks it calls another one that does the same. With mutex this is allowed. With fast_mutex, count on it to make the thread wait for itself forever. Use mutex unless you are sure this can't happen.

The class fast_mutex_lock does for a fast_mutex what mutex_lock does for a mutex. It has the constructors `fast_mutex_lock(fast_mutex@ target)` and `fast_mutex_lock(fast_mutex@ target, uint milliseconds)`, and the method `void unlock()`.

## Example:
```NVGT
#pragma console
fast_mutex log_mutex;
string[] log_lines;

void add_log(const string&in text) {
	fast_mutex_lock guard(log_mutex);
	log_lines.insert_last(text);
}

void worker(dictionary@ args) {
	for (int i = 0; i < 100; i++) add_log("worker " + i);
}

void main() {
	thread t;
	t.start(worker);
	for (int i = 0; i < 100; i++) add_log("main " + i);
	t.join();
	println("There are " + log_lines.length() + " lines."); // 200
}
```
