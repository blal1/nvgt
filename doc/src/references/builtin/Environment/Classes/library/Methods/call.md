# call
Calls a function in the loaded library.

`var@ call(const string& in signature, ...);`

## Arguments:
* const string& in signature: the C-style function signature.
* ...: the arguments to pass to the function, matching the types in the signature.

## Returns:
var@: the return value wrapped in a variant, or an empty variant for void functions.

## Remarks:
The signature format is: `return_type function_name(param_type1, param_type2, ...);`

Supported types include: `void`, `bool`, `int8`, `uint8`, `int16`, `uint16`, `int`, `int32`, `uint`, `uint32`, `int64`, `uint64`, `float`, `double`, `char`, `short`, `long`, and pointer types ending in `*`.

When passing NVGT strings to `char*` parameters, they are automatically converted to null-terminated C strings. For `wchar*` parameters on Windows, strings are converted from UTF-8 to UTF-16.

Pointer return types like `char*` and `wchar*` are automatically converted back to NVGT strings. Other pointer types are returned as `uint64` addresses.

If you need to call the same function repeatedly, use `get()` to obtain a `library_function` handle for better performance.

## Example:
```nvgt
void main() {
	library lib;
	lib.load("kernel32.dll");
	
	// Get the current process ID
	var@ pid = lib.call("uint GetCurrentProcessId();");
	alert("Process ID", pid);
	
	// Sleep for 1 second
	lib.call("void Sleep(uint);", 1000);
}
```
