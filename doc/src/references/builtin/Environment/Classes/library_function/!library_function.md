# library_function
Represents a prepared function handle from a loaded library that can be called repeatedly with high efficiency.

## Remarks:
A `library_function` handle is obtained by calling the `get()` method on a library object. Once obtained, it can be called like a regular function using the function call operator.

Using a library_function is more efficient than repeatedly calling `library.call()` with the same signature, because the function lookup, signature parsing, and libffi preparation only happen once when the handle is created.

The handle remains valid as long as the parent library is loaded. If the library is unloaded, the handle becomes invalid and attempting to call it will throw an exception.

## Example:
```nvgt
void main() {
	library lib;
	lib.load("kernel32.dll");
	
	// Get a function handle
	library_function@ beep = lib.get("bool Beep(uint, uint);");
	
	// Call it multiple times
	beep(440, 200);  // A4 note, 200ms
	beep(523, 200);  // C5 note, 200ms
	beep(659, 400);  // E5 note, 400ms
}
```
