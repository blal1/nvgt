# atomic_t
A variable that several threads can safely read and change at the same time.

This section describes every atomic type at once. In it, `atomic_T` stands for the name of the actual class, such as `atomic_int`, and `T` stands for the type of the value it holds, such as `int`. There is no class named atomic_T.

`atomic_T();`

## Remarks:
Ordinary variables are not safe to share between threads. Even `counter++` is really three steps, reading the value, adding 1 and writing the result, so when two threads do it at once, one of the additions can be lost. An operation on an atomic variable is indivisible: no other thread can see or interrupt it half way.

These are the available types and what they hold:
* atomic_bool: bool
* atomic_int and atomic_int32: int
* atomic_uint and atomic_uint32: uint
* atomic_int8, atomic_int16 and atomic_int64: int8, int16 and int64
* atomic_uint8, atomic_uint16 and atomic_uint64: uint8, uint16 and uint64
* atomic_float and atomic_double: float and double
* atomic_signed_lock_free and atomic_unsigned_lock_free: a signed and an unsigned integer of a size chosen by the platform because waiting on it is efficient there, int64 and uint64 on Windows. They only exist if the compiler NVGT was built with provides them, so prefer the types with a fixed size.

Not every type has every method:
* All of them have store, load, exchange, compare_exchange_weak, compare_exchange_strong, wait, notify_one, notify_all, is_lock_free and is_always_lock_free, and can be assigned a T and used wherever a T is expected.
* The integer types also have fetch_add, fetch_sub, fetch_and, fetch_or, fetch_xor, `++`, `--`, `+=`, `-=`, `&=`, `|=` and `^=`.
* The floating point types also have fetch_add, fetch_sub, `+=` and `-=`, on platforms whose C++ standard library supports them. They have no `++` or `--`.

A new atomic variable holds 0, or false for atomic_bool. It can also be given its first value directly, as in `atomic_int lives = 3;`.

Only single operations are atomic. `hits = hits + 1;` is a load followed by a store, during which another thread can change the variable, so write `hits++;` or `hits += 1;` instead. When several variables must change together, use a mutex.

Most methods take an optional memory_order, which controls how the operation is ordered relative to other memory accesses. The default, `MEMORY_ORDER_SEQ_CST`, is the strictest and the easiest to reason about, so leave it alone unless you know exactly why you need another.

There is also atomic_flag, a minimal boolean with its own documentation.

## Example:
```NVGT
#pragma console
atomic_int hits;

void worker(dictionary@ args) {
	for (int i = 0; i < 1000; i++) hits++;
}

void main() {
	thread@[] threads;
	for (int i = 0; i < 4; i++) {
		thread t;
		t.start(worker);
		threads.insert_last(t);
	}
	for (uint i = 0; i < threads.length(); i++) threads[i].join();
	println("Hits: " + hits.load()); // Always 4000. With a plain int, it could be less.
}
```
