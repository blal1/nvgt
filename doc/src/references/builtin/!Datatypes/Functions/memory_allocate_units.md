# memory_allocate_units
Allocate a block of memory for a number of elements, initialized to zero.

`uint64 memory_allocate_units(uint64 unit_size, uint64 unit_count);`

## Arguments:
* uint64 unit_size: the size of each element in bytes.
* uint64 unit_count: the number of elements to allocate.

## Returns:
uint64: the address of the allocated memory, or 0 on failure.

## Remarks:
This function allocates memory for an array of elements. The total size allocated is `unit_size * unit_count` bytes. Unlike `memory_allocate()`, the allocated memory is initialized to zero.

This is useful when allocating arrays where you want all elements to start with a known value.

The returned address can be used with `memory_buffer` to read and write data.

**Important:** Memory allocated with this function must be freed with `memory_free()` when no longer needed.

This function wraps the C standard library's `calloc()` function.

## Example:
```NVGT
void main() {
	// Allocate an array of 10 int32 values (40 bytes), all initialized to 0
	uint64 addr = memory_allocate_units(4, 10);
	if (addr == 0) {
		alert("Error", "Memory allocation failed");
		return;
	}
	
	// Create a memory buffer to access the array
	memory_buffer<int> buffer(addr, 10);
	
	// All values should be 0
	alert("First value", buffer[0]);
	
	// Set some values
	buffer[0] = 100;
	buffer[5] = 500;
	
	alert("Modified first", buffer[0]);
	alert("Modified sixth", buffer[5]);
	
	// Free the memory
	memory_free(addr);
}
```
