# memory_allocate
Allocate a block of memory.

`uint64 memory_allocate(uint64 size);`

## Arguments:
* uint64 size: the number of bytes to allocate.

## Returns:
uint64: the address of the allocated memory, or 0 on failure.

## Remarks:
This function allocates a contiguous block of memory of the specified size. The memory contents are uninitialized and may contain arbitrary data.

The returned address can be used with `memory_buffer` to read and write data to the allocated memory.

**Important:** Memory allocated with this function must be freed with `memory_free()` when no longer needed. Failure to free allocated memory results in a memory leak.

This function wraps the C standard library's `malloc()` function.

## Example:
```NVGT
void main() {
	// Allocate 256 bytes
	uint64 addr = memory_allocate(256);
	if (addr == 0) {
		alert("Error", "Memory allocation failed");
		return;
	}
	
	alert("Allocated at", addr);
	
	// Use memory_writer to write data
	memory_writer@ writer = memory_writer(addr, 256);
	writer << "Hello, Memory!";
	writer.close();
	
	// Read it back
	memory_reader@ reader = memory_reader(addr, 256);
	string data;
	reader >> data;
	reader.close();
	alert("Read back", data);
	
	// Free the memory
	memory_free(addr);
}
```
