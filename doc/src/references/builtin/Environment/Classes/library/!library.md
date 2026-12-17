# library
The library class allows you to load and call functions from external dynamic link libraries (DLLs on Windows, shared objects on Linux/macOS).

```nvgt
library();
```

## Remarks:
The library object provides a way to call native C functions from external libraries. This is useful for accessing operating system APIs, third-party libraries, or any native code not directly exposed by NVGT.

When a library object is first created, it is inactive. You must call the `load()` method with the filename of a DLL/shared object to associate it with the library.

**Warning:** Using this class requires careful attention to function signatures, calling conventions, and memory management. Incorrect usage can cause crashes, memory corruption, or undefined behavior. Always consult the documentation for the library you're calling and verify function signatures carefully.

The library uses libffi internally to handle function calls with varying argument types. Supported parameter types include:
* Primitive types: `void`, `bool`, `int8`, `uint8`, `int16`, `uint16`, `int`, `int32`, `uint`, `uint32`, `int64`, `uint64`, `float`, `double`
* C-style type aliases: `char`, `uchar`, `short`, `ushort`, `long`, `ulong`
* Pointers: Any type ending in `*` (e.g., `char*`, `int*`, `void*`)

String arguments passed to `char*` parameters are automatically converted to null-terminated C strings. On Windows, strings passed to `wchar*` parameters are automatically converted from UTF-8 to UTF-16.

## Example:
```nvgt
void main() {
	library lib;
	lib.load("user32.dll");
	
	// Show a Windows message box
	// int MessageBoxA(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType)
	var@ result = lib.call("int MessageBoxA(int, char*, char*, int);",
		0,  // hWnd (null)
		"Hello from NVGT!",  // Message text
		"Library Demo",  // Window title
		0x40  // MB_ICONINFORMATION
	);
}
```
