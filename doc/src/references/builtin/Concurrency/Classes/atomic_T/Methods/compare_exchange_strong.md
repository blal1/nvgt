# compare_exchange_strong
Replaces the value with a new one, but only if it is still the one you expect.

1. `bool compare_exchange_strong(T&inout expected, T desired, memory_order order = MEMORY_ORDER_SEQ_CST);`
2. `bool compare_exchange_strong(T&inout expected, T desired, memory_order success, memory_order failure);`

## Arguments:
* T&inout expected: a variable holding the value you expect to find. If the atomic variable holds something else, that value is written here.
* T desired: the value to store if the atomic variable held `expected`.
* memory_order order = MEMORY_ORDER_SEQ_CST (1): the memory order of the operation.
* memory_order success (2): the memory order used if the value is replaced.
* memory_order failure (2): the memory order used if it isn't. It must not be `MEMORY_ORDER_RELEASE` or `MEMORY_ORDER_ACQ_REL`, for which the behavior is undefined.

## Returns:
bool: true if the value was replaced, false if the atomic variable didn't hold `expected`.

## Remarks:
This is available on all atomic types.

The comparison and the replacement happen as one step. This makes it possible to build operations which have no method of their own: load the value, work out the new one, then try to store it, and start again with the new value of `expected` if another thread changed the variable in the meantime.

Values are compared bit by bit, which matters for the floating point types: 0.0 and -0.0 count as different.

compare_exchange_weak() does the same but may fail for no reason, which is fine in a loop that tries again anyway. Use this version when there is no loop.

## Example:
```NVGT
#pragma console
atomic_int best_score;

// Store a score only if it is better than the best one, whatever other threads are doing.
void submit_score(int score) {
	int current = best_score.load();
	while (score > current && !best_score.compare_exchange_strong(current, score)) {} // On failure, current receives the latest value.
}

void main() {
	submit_score(50);
	submit_score(20);
	submit_score(70);
	println("Best score: " + best_score.load()); // 70
}
```
