# opIndex
Access an element in the memory buffer by index.

```
T& memory_buffer::opIndex(uint64 index);
const T& memory_buffer::opIndex(uint64 index);
```

## Arguments:
* uint64 index: the zero-based index of the element to access.

## Returns:
T& or const T&: a reference to the element at the specified index.

## Remarks:
This operator allows array-style access to elements in the memory buffer using the [] syntax. The index is multiplied by the element size to calculate the actual byte offset. If the index is out of bounds and the buffer has a known size, an exception is thrown.

## Example:
```nvgt
void main() {
	int[] numbers = {10, 20, 30, 40};
	memory_buffer<int> buf(numbers.address(), 4);
	
	// Read values
	for (uint i = 0; i < 4; i++) {
		alert("Element " + i, buf[i]);
	}
	
	// Modify a value
	buf[1] = 25;
	alert("Modified element 1", numbers[1]); // Now 25
}
```
