# get
Retrieves a function of the library, to call it several times.

`library_function@ library::get(const string&in signature);`

## Arguments:
* const string&in signature: the declaration of the function, in the form `return_type name(type, type)`. See the library class for the types.

## Returns:
library_function@: an object that you can call like a function.

## Remarks:
An exception is thrown if no library is loaded, if the signature can't be understood or if the library has no such function.

The library keeps the functions that it has already prepared, so calling get twice with the same signature gives the same function.

## Example:
```NVGT
void main() {
	if (!system_is_windows) return;
	library lib;
	if (!lib.load("kernel32.dll")) return;
	library_function@ mul_div = lib.get("int MulDiv(int, int, int)");
	string results;
	for (int i = 1; i <= 5; i++) results += int(mul_div(i, 100, 5)) + " ";
	alert("The results are", results); // Displays 20 40 60 80 100.
}
```
