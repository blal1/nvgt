# resize
Resizes the array to the specified size, and initializes all resulting new elements to their default values.

`void array::resize(uint length);`

## Arguments:
* uint length: how big to resize the array to

## Remarks:
If the new size is smaller than the existing number of elements, items are removed from the end of the array. `resize(0)` empties it.

## Example:
```NVGT
void main() {
	int[] numbers = {1, 2, 3};
	numbers.resize(5); // 1, 2, 3, 0, 0
	alert("Last item", numbers[4]);
	numbers.resize(0);
	alert("Empty?", numbers.is_empty());
}
```
