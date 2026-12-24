# opAssign
Assign array data to the memory buffer.

`memory_buffer<T>& memory_buffer::opAssign(array<T>@+ array);`

## Arguments:
* array<T>@+ array: an array whose contents will be copied into the buffer.

## Returns:
memory_buffer<T>&: a reference to this memory buffer after the assignment.

## Remarks:
This operator copies data from an array into the memory buffer. The number of elements copied is the minimum of the array size and the buffer size. If the array is null, the buffer is zeroed. This is useful for initializing or updating raw memory from managed array data.

## Example:
```NVGT
void main() {
	uint8[] data = {65, 66, 67, 68}; // "ABCD"
	string buffer_str;
	buffer_str.resize(4);
	memory_buffer<uint8> buf(buffer_str.address, 4);
	buf = data;
	alert("Buffer contents", buffer_str);
}
```
