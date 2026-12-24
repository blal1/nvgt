# reserve
Allocates the memory needed to hold the given number of items, without adding any items.

`void array::reserve(uint length);`

## Arguments:
* uint length: the number of items to make room for.

## Remarks:
The length of the array doesn't change. This method only affects speed.

An array keeps its items in one block of memory. When an item is added and the block is full, a new block with room for exactly one more item is allocated, and everything is moved there. So if you add 5000 items with insert_last one after the other, this happens nearly 5000 times. If you call reserve(5000) first, it happens once.

It is worth using before loops that add many items when you know roughly how many there will be. For small arrays it makes no noticeable difference.

If the array already has room for that many items, nothing happens.

## Example:
```NVGT
void main() {
	int[] squares;
	squares.reserve(5000);
	for (int i = 0; i < 5000; i++) squares.insert_last(i * i);
	alert("Number of items", squares.length()); // 5000
}
```
