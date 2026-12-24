# library
This class calls functions of libraries that are written in another language, such as the DLL files of Windows.

`library();`

## Remarks:
Create a library object, load a file with the load method, then use call to run one of its functions. The function is described by a signature similar to its declaration in C, without the names of the parameters, for example `int MulDiv(int, int, int)`.

These types can be used in a signature:
* void: no value. Only for the return type, or alone in the parentheses if there are no parameters.
* bool, char, uchar, int8, uint8: 1 byte.
* short, ushort, int16, uint16: 2 bytes.
* int, uint, int32, uint32, long, ulong: 4 bytes. Be careful with long outside of Windows, where it usually has 8 bytes in C: use int64 there.
* int64, uint64: 8 bytes.
* float and double: numbers with decimals.
* Any type followed by an asterisk, such as `void*`: an address in memory.

When a parameter is `char*`, or any other pointer except `wchar*`, you can pass a string, and the function receives the address of its text. On Windows, a string passed to a `wchar*` parameter is converted to UTF-16 first, which is what the functions of Windows whose name ends with W expect. If you pass a number to a pointer parameter, it is used as the address itself, so 0 means a null pointer.

A result of type `char*`, or `wchar*` on Windows, is converted to a string. Any other pointer is given as a uint64.

An unknown type name is not an error: it is treated as a pointer. Check the spelling carefully.

## Differences with BGT:
In BGT, call returned a dictionary that contained the result and the new values of the parameters. In NVGT, it returns a var that contains the result only. If a function writes to memory through one of its parameters, you must give it the address of a buffer and read the buffer afterwards. The page of string_create_from_pointer has an example.

## Warning:
Nothing can check that a signature is right. With a wrong one, or with a wrong address, the function reads or writes in the wrong place, and the game usually crashes. This can't be caught with a try block. Also, only load libraries that you trust, because their code can do everything that your game can.

A library only works on the system and the processor that it was made for, so check system_is_windows and similar properties if your game runs on several systems.

## Example:
```NVGT
void main() {
	if (!system_is_windows) {
		alert("Sorry", "This example uses a library of Windows.");
		return;
	}
	library lib;
	if (!lib.load("kernel32.dll")) {
		alert("Error", "The library could not be loaded.");
		return;
	}
	// MulDiv multiplies the first two numbers and divides the result by the third.
	int result = lib.call("int MulDiv(int, int, int)", 10, 6, 4);
	alert("10 times 6 divided by 4 is", result); // Displays 15.
	int length = lib.call("int lstrlenW(wchar*)", "hello");
	alert("The number of characters in hello is", length); // Displays 5.
}
```
