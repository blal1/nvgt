# opIndex
Access an element in the memory buffer by index.

```
T& memory_buffer::opIndex(uint64 index);
const T& memory_buffer::opIndex(uint64 index) const;
```

## Arguments:
* uint64 index: the zero-based index of the element to access.

## Returns:
T& or const T&: a reference to the element at the specified index.

## Remarks:
This operator allows array-style access to elements in the memory buffer using the [] syntax. The index is multiplied by the element size to calculate the actual byte offset. If the index is out of bounds and the buffer has a known size, an exception is thrown.

## Example:
```NVGT
void main() {
	string text = "Hello";
	memory_buffer<uint8> buf(text.address, text.length());
	alert("First byte", int(buf[0])); // 72, the number of the letter H
	buf[0] = 74; // The letter J
	alert("Text", text); // Jello, since the buffer refers to the memory of the string.
}
```
