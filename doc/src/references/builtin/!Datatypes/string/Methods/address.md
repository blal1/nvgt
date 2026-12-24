# address
Get the memory address of the string's internal buffer.

`const uint64 string::address;`

## Returns:
uint64: the memory address of the string's data, or 0 if the string is empty. It can't be changed.

## Remarks:
This property provides raw memory access to the string's internal character buffer. It is primarily useful for interfacing with low-level APIs that require a pointer to string data, such as when working with `memory_buffer` or `memory_reader`/`memory_writer` streams. The address is only valid as long as the string exists and isn't changed: any method that changes the length can move the data elsewhere. Never write beyond the length of the string, since this can crash the program.

## Example:
```nvgt
void main() {
	string text = "Hello";
	uint64 addr = text.address;
	if (addr != 0) {
		alert("Address", addr);
		memory_buffer<uint8> buf(addr, text.length());
		alert("First byte", int(buf[0])); // Should be 72 ('H')
	}
}
```
