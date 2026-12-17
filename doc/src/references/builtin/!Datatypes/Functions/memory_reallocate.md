# memory_reallocate
Resize a previously allocated memory block.

`uint64 memory_reallocate(uint64 ptr, uint64 size);`

## Arguments:
* uint64 ptr: the address of the memory block to resize.
* uint64 size: the new size in bytes.

## Returns:
uint64: the address of the reallocated memory, or 0 on failure.

## Remarks:
This function changes the size of a memory block that was previously allocated with `memory_allocate()`, `memory_allocate_units()`, or `memory_reallocate()`.

If the new size is larger, the contents of the old block are preserved and the new portion is uninitialized. If the new size is smaller, the contents are preserved up to the new size.

The returned address may be different from the original address if the memory had to be moved to accommodate the new size. After a successful reallocation, the old address is no longer valid.

If the reallocation fails, 0 is returned and the original memory block remains valid and unchanged.

If ptr is 0, this function behaves like `memory_allocate(size)`.

This function wraps the C standard library's `realloc()` function.

## Example:
```NVGT
void main() {
	// Start with a small allocation
	uint64 addr = memory_allocate(64);
	if (addr == 0) {
		alert("Error", "Initial allocation failed");
		return;
	}
	
	// Write some data
	memory_writer@ writer = memory_writer(addr, 64);
	writer << "Hello";
	writer.close();
	
	// Need more space - reallocate
	uint64 new_addr = memory_reallocate(addr, 256);
	if (new_addr == 0) {
		alert("Error", "Reallocation failed");
		memory_free(addr);
		return;
	}
	
	// Original data is preserved
	memory_reader@ reader = memory_reader(new_addr, 256);
	string data;
	reader >> data;
	reader.close();
	alert("Preserved data", data);
	
	// Free the memory (using new address!)
	memory_free(new_addr);
}
```
