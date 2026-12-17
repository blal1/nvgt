# string_create_from_pointer
Creates an NVGT string from a raw memory pointer to a C-style null-terminated string or a fixed-length buffer.

`string string_create_from_pointer(uint64 ptr, uint64 length);`

## Arguments:
* uint64 ptr: the memory address of the C string or buffer.
* uint64 length: the number of bytes to read. If 0, reads until a null terminator is found.

## Returns:
string: a new NVGT string containing the data, or an empty string if ptr is null.

## Remarks:
This function is primarily useful when working with the library class and native code that returns string data through pointers. It allows you to convert C-style strings back to NVGT strings.

**Warning:** This function reads directly from memory. Passing an invalid pointer or incorrect length can cause crashes or read garbage data. Only use this with valid pointers obtained from known sources.

When length is 0, the function treats the memory as a null-terminated string and reads until it finds a zero byte. When length is non-zero, exactly that many bytes are read regardless of null terminators.

## Example:
```nvgt
void main() {
	library lib;
	lib.load("kernel32.dll");
	
	// GetComputerNameA writes to a buffer and returns success/failure
	// We need to pass a pointer to a buffer
	string buffer;
	buffer.resize(256);
	uint size = 256;
	
	var@ result = lib.call("bool GetComputerNameA(uint64, uint*);", buffer.address, size);
	
	if (result) {
		// The buffer now contains the computer name
		string name = string_create_from_pointer(buffer.address, 0);  // Read until null
		alert("Computer Name", name);
	}
}
```
