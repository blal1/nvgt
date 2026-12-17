# opCall
Calls the function with the given arguments.

`var@ opCall(...);`

## Arguments:
* ...: the arguments to pass to the function, matching the types specified in the signature when the handle was created.

## Returns:
var@: the return value wrapped in a variant, or an empty variant for void functions.

## Remarks:
The arguments must match the types specified in the function signature. NVGT strings passed to `char*` parameters are automatically converted to C strings. On Windows, strings passed to `wchar*` are converted from UTF-8 to UTF-16.

Throws an exception if the handle has been invalidated (e.g., the parent library was unloaded).

## Example:
```nvgt
void main() {
	library lib;
	lib.load("user32.dll");
	
	library_function@ msgBox = lib.get("int MessageBoxA(int, char*, char*, int);");
	
	// Call using the function call operator
	var@ result = msgBox(0, "Message", "Title", 0);
	
	// The result contains the return value as an int
	int button_pressed = result;
}
```
