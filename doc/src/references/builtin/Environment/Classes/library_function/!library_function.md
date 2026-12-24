# library_function
A function of a library, ready to be called.

## Remarks:
You can't create such an object yourself: it is returned by the get method of the library class. Call it as if it was a normal function, with the arguments that its signature describes.

It can be used as long as the library is loaded. If the library is unloaded, the valid property becomes false, and calling the function throws an exception.

## Example:
```NVGT
void main() {
	if (!system_is_windows) return;
	library lib;
	if (!lib.load("kernel32.dll")) return;
	library_function@ mul_div = lib.get("int MulDiv(int, int, int)");
	int result = mul_div(10, 6, 4);
	alert("10 times 6 divided by 4 is", result); // Displays 15.
	lib.unload();
	alert("The function can still be called", mul_div.valid ? "yes" : "no"); // Displays no.
	alert("The reason is", mul_div.error); // Displays "library was unloaded".
}
```
