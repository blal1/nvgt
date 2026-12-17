# memory_free
Free a block of previously allocated memory.

`void memory_free(uint64 ptr);`

## Arguments:
* uint64 ptr: the address of the memory block to free.

## Remarks:
This function releases memory that was previously allocated with `memory_allocate()`, `memory_allocate_units()`, or `memory_reallocate()`.

After calling this function, the memory at the given address is no longer valid and must not be accessed. Using freed memory leads to undefined behavior.

It is safe to pass 0 to this function; it will have no effect.

**Important:** Each allocated block should be freed exactly once. Freeing the same memory twice (double-free) causes undefined behavior.

This function wraps the C standard library's `free()` function.

## Example:
```NVGT
void main() {
	// Allocate memory
	uint64 addr = memory_allocate(100);
	if (addr == 0) {
		alert("Error", "Allocation failed");
		return;
	}
	
	// Use the memory...
	memory_writer@ writer = memory_writer(addr, 100);
	writer << "Some data";
	writer.close();
	
	// Free when done
	memory_free(addr);
	
	// addr is now invalid - don't use it!
	alert("Done", "Memory freed successfully");
}
```
