# get
Retrieves a function handle for repeated calls to the same function.

`library_function@ get(const string& in signature);`

## Arguments:
* const string& in signature: the C-style function signature including return type, name, and parameter types.

## Returns:
library_function@: a handle to the prepared function, or throws an exception if the function cannot be found or the signature is invalid.

## Remarks:
The signature format is: `return_type function_name(param_type1, param_type2, ...);`

For functions with no parameters, use either `void` or empty parentheses: `int GetValue(void);` or `int GetValue();`

Function handles are cached internally, so calling `get()` multiple times with the same signature returns the same underlying handle (with an additional reference).

Using `get()` to obtain a `library_function` handle is more efficient than `call()` when you need to invoke the same function multiple times, as the function lookup and signature parsing only happens once.

## Example:
```nvgt
void main() {
	library lib;
	lib.load("user32.dll");
	
	// Get a reusable function handle
	library_function@ msgBox = lib.get("int MessageBoxA(int, char*, char*, int);");
	
	// Call it multiple times efficiently
	msgBox(0, "First message", "Title", 0);
	msgBox(0, "Second message", "Title", 0);
}
```
