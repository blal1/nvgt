# add_capacity
Changes the most threads the pool may create.

`void add_capacity(int modifier);`

## Arguments:
* int modifier: the number to add to the capacity, or a negative number to lower it.

## Example:
```NVGT
void main() {
	thread_pool pool(2, 4);
	int before = pool.capacity;
	pool.add_capacity(4); // Loading a level needs more at once.
	alert("Capacity", before + " threads before, " + pool.capacity + " now"); // 4 before, 8 now
}
```
