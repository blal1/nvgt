# opCall
Calls the function with the given arguments.

`var@ library_function::opCall(...);`

## Arguments:
* ...: the arguments to pass to the function, in the order of the signature that was given to the get method.

## Returns:
var@: the result of the function, which you can assign to a variable of the right type. It is empty if the return type is void.

## Remarks:
The arguments are converted as the page of the library class explains.

An exception is thrown if there are fewer arguments than the signature says, or if the library has been unloaded.

## Example:
```NVGT
void main() {
	if (!system_is_windows) return;
	library lib;
	if (!lib.load("kernel32.dll")) return;
	library_function@ text_length = lib.get("int lstrlenW(wchar*)");
	int length = text_length("hello");
	alert("The number of characters in hello is", length); // Displays 5.
}
```
