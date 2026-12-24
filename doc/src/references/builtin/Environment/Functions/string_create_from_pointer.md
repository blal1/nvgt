# string_create_from_pointer
Creates a string from data at a given address in memory.

`string string_create_from_pointer(uint64 ptr, uint64 length);`

## Arguments:
* uint64 ptr: the address of the data.
* uint64 length: the number of bytes to copy, or 0 to stop at the first null character.

## Returns:
string: a copy of the data, or an empty string if ptr is 0.

## Remarks:
You only need this function with the library class, when a function of a library gives you text or data through an address instead of returning it.

If the length is not 0, exactly this number of bytes is copied, including null characters.

Nothing can check that the address is right. With a wrong address or a length that is too big, the game crashes or you receive random data.

To give a function some memory in which it can write, resize a string to the right number of bytes and pass its address property, as in the example. The string must continue to exist, and must not be modified, until the function has finished.

## Example:
```NVGT
void main() {
	if (!system_is_windows) return;
	library lib;
	if (!lib.load("kernel32.dll")) return;
	// GetComputerNameA writes the name in the first buffer.
	// The second one contains the size of the first, as a number of 4 bytes.
	string buffer;
	buffer.resize(256);
	datastream stream;
	stream.write_uint(buffer.length());
	string size = stream.str();
	int success = lib.call("int GetComputerNameA(void*, void*)", buffer.address, size.address);
	if (success != 0) {
		string name = string_create_from_pointer(buffer.address, 0);
		alert("The name of this computer is", name);
	}
}
```
