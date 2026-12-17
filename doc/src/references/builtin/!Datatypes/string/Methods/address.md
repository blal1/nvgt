# address
Get the memory address of the string's internal buffer.

`uint64 string::address { get; }`

## Returns:
uint64: the memory address of the string's data, or 0 if the string is empty.

## Remarks:
This property provides raw memory access to the string's internal character buffer. It is primarily useful for interfacing with low-level APIs that require a pointer to string data, such as when working with `memory_buffer` or `memory_reader`/`memory_writer` streams. Use with caution, as modifying data at this address directly can corrupt the string.

## Example:
```nvgt
void main() {
	string text = "Hello";
	uint64 addr = text.address;
	if (addr != 0) {
		alert("Address", addr);
		memory_buffer<uint8> buf(addr, text.length());
		alert("First byte", buf[0]); // Should be 72 ('H')
	}
}
```
