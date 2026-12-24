# compare_exchange_weak
Replaces the value with a new one, but only if it is still the one you expect. This version may occasionally fail even though the value matches.

1. `bool compare_exchange_weak(T&inout expected, T desired, memory_order order = MEMORY_ORDER_SEQ_CST);`
2. `bool compare_exchange_weak(T&inout expected, T desired, memory_order success, memory_order failure);`

## Arguments:
* T&inout expected: a variable holding the value you expect to find. If the call fails, the actual value is written here.
* T desired: the value to store if the atomic variable held `expected`.
* memory_order order = MEMORY_ORDER_SEQ_CST (1): the memory order of the operation.
* memory_order success (2): the memory order used if the value is replaced.
* memory_order failure (2): the memory order used if it isn't. It must not be `MEMORY_ORDER_RELEASE` or `MEMORY_ORDER_ACQ_REL`, for which the behavior is undefined.

## Returns:
bool: true if the value was replaced, false otherwise.

## Remarks:
This is available on all atomic types.

Some processors implement this in a way that can fail for no reason even though the value was the expected one. Hiding that from you is what compare_exchange_strong() does. If your code calls the method in a loop until it succeeds, an extra failure only costs one more round, so use this version. Without a loop, use compare_exchange_strong().

## Example:
```NVGT
#pragma console
atomic_int health = 30;

// Take some health away without ever going below 0.
void damage(int amount) {
	int current = health.load();
	while (!health.compare_exchange_weak(current, current > amount ? current - amount : 0)) {} // On failure, current receives the latest value.
}

void main() {
	damage(20);
	damage(20);
	println("Health: " + health.load()); // 0
}
```
