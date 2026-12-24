# atomic_flag
An `atomic_flag` is a fundamental synchronization primitive that represents the simplest form of an atomic boolean flag that supports atomic test-and-set and clear operations. The `atomic_flag` type is specifically designed to guarantee atomicity without the need for locks, ensuring that operations on the flag are performed as indivisible actions even in the presence of concurrent threads. Unlike `atomic_bool`, `atomic_flag` does not provide load or store operations.

```nvgt
atomic_flag();
```

## Remarks:
A new atomic_flag is clear, meaning false.

Unlike all other atomic types, `atomic_flag` is guaranteed to be lock-free.

## Example:
```NVGT
#pragma console
atomic_flag bonus_taken;

// Several threads try to take the bonus, but only the first one gets it.
void take_bonus(dictionary@ args) {
	if (!bonus_taken.test_and_set()) println("One thread got the bonus.");
}

void main() {
	thread@[] threads;
	for (int i = 0; i < 5; i++) {
		thread t;
		t.start(take_bonus);
		threads.insert_last(t);
	}
	for (uint i = 0; i < threads.length(); i++) threads[i].join();
}
```
