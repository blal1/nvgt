# atomic_thread_fence
Establishes a memory synchronization ordering between threads without an associated atomic operation.

`void atomic_thread_fence(memory_order order);`

## Arguments:
* memory_order order: the memory ordering constraint to apply.

## Remarks:
A thread fence (also called a memory barrier) is a synchronization primitive that enforces ordering constraints on memory operations without being tied to a specific atomic variable. It prevents the compiler and CPU from reordering memory accesses across the fence in ways that would violate the specified memory order.

Games almost never need this. It exists for writing data structures that work without locks, where one fence can order several relaxed atomic operations. The default memory order of the atomic types, or a mutex, already gives you the ordering you need.

Memory order values:
* `MEMORY_ORDER_RELAXED`: No synchronization (rarely useful for fences)
* `MEMORY_ORDER_ACQUIRE`: reads and writes after the fence can't be moved before the reads that precede it
* `MEMORY_ORDER_RELEASE`: reads and writes before the fence can't be moved after the writes that follow it
* `MEMORY_ORDER_ACQ_REL`: Combines acquire and release semantics
* `MEMORY_ORDER_SEQ_CST`: Full sequential consistency

## Example:
```nvgt
atomic_bool ready;
int data = 0;

void producer() {
	data = 42;  // Non-atomic write
	atomic_thread_fence(MEMORY_ORDER_RELEASE);  // Ensure data is visible
	ready.store(true, MEMORY_ORDER_RELAXED);
}

void consumer() {
	while (!ready.load(MEMORY_ORDER_RELAXED)) { }
	atomic_thread_fence(MEMORY_ORDER_ACQUIRE);  // Ensure we see data
	// data is now guaranteed to be 42
}
```
