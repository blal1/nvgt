# opImplConv
Implicitly convert the memory buffer to an array.

`array<T>@ memory_buffer::opImplConv();`

## Returns:
array<T>@: a new array containing a copy of all elements in the memory buffer.

## Remarks:
This operator allows implicit conversion of a memory buffer to an array. A new array is created and the buffer's contents are copied into it. This is useful when you need to work with raw memory data using NVGT's array methods, or when passing memory data to functions expecting arrays.

## Example:
```nvgt
void main() {
	string text = "Hello";
	memory_buffer<uint8> buf(text.address, text.length());
	uint8[]@ arr = buf; // Implicit conversion
	
	for (uint i = 0; i < arr.length(); i++) {
		alert("Byte " + i, arr[i] + " ('" + string_from_codepoint(arr[i]) + "')");
	}
}
```
