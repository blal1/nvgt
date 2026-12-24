# print
Write values to the console, and stay on the same line.

`void print(const ?&in value1 = null, const ?&in value2 = null, ...);`

## Arguments:
* const ?&in value1, value2 and so on: up to 16 values of any type.

## Remarks:
The values are separated by a space. Nothing is added at the end, use println to end the line.

Numbers, strings, booleans, enums, arrays, dictionaries and vectors are converted to readable text. For an object of a class of your own, only the name of the class and an address are written, so convert it to a string yourself.

On Windows, a compiled game has no console unless the script contains `#pragma console`.

The output goes to the standard output stream, like that of the cout object. Unlike cout, this function doesn't let you choose the number of decimal places.

## Example:
```NVGT
#pragma console
void main() {
	print("Loading");
	for (int i = 0; i < 3; i++) print(".");
	println(" done.");
}
```
