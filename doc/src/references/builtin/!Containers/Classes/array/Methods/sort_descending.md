# sort_descending
Sorts an array in descending order.

1. `void array::sort_descending();`
2. `void array::sort_descending(uint startAt, uint count);`

## Arguments (2):
* uint startAt: The index to start sorting from.
* uint count: The number of elements to sort.

## Remarks:
The array is sorted in place, with the largest item first.

Strings are compared byte by byte, so that all English capital letters come before the small ones. To sort objects or handles, their class must have an opCmp method, otherwise an exception is thrown. The sort method lets you define another order for each call. Objects that are equal keep their order. While opCmp runs, the array can't be made longer or shorter, and exceptions that opCmp throws are ignored.

In the second version, an index out of bounds exception is thrown if there are fewer than count items from startAt on.

## Example:
```NVGT
void main() {
	string[] items = {"sword", "torch", "rope"};
	items.sort_descending();
	alert("Items", join(items, ", ")); // torch, sword, rope
}
```
