# call
Calls a function in the loaded library.

`var@ library::call(const string&in signature, ...);`

## Arguments:
* const string&in signature: the declaration of the function, in the form `return_type name(type, type)`. See the library class for the types.
* ...: the arguments to pass to the function, in the order of the signature.

## Returns:
var@: the result of the function, which you can assign to a variable of the right type. It is empty if the return type is void.

## Remarks:
An exception is thrown if no library is loaded, if the signature can't be understood, if the library has no such function or if there are fewer arguments than the signature says.

On Windows, many functions that deal with text exist in two versions, whose names end with A and W, and the name without this letter doesn't exist in the library. Prefer the W version with `wchar*` parameters, because the A version doesn't understand UTF-8.

If you call the same function many times, the get method avoids writing the signature again.

## Example:
```NVGT
void main() {
	if (!system_is_windows) return;
	library lib;
	if (!lib.load("kernel32.dll")) return;
	uint process_id = lib.call("uint GetCurrentProcessId()");
	alert("Process ID", process_id);
	try {
		lib.call("int NoSuchFunction()");
	} catch {
		alert("Error", get_exception_info()); // The library doesn't have this function.
	}
}
```
