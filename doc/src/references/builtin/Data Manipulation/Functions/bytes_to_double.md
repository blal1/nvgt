# bytes_to_double
Convert an 8-byte string to a double-precision floating-point number.

`double bytes_to_double(const string&in data);`

## Arguments:
* const string&in data: an 8-byte string containing the binary representation of a double.

## Returns:
double: the double value represented by the bytes, or 0.0 if the string is not exactly 8 bytes.

## Remarks:
This function interprets the 8 bytes of the input string as the IEEE 754 binary representation of a double-precision floating-point number, using the native byte order of the system.

The input string must be exactly 8 bytes long. If it is any other length, the function returns 0.0.

This function is the inverse of `double_to_bytes()`.

## Example:
```NVGT
void main() {
	double original = 3.14159265358979;
	
	// Convert to bytes
	string bytes = double_to_bytes(original);
	alert("Bytes length", bytes.length());
	
	// Convert back
	double restored = bytes_to_double(bytes);
	alert("Restored", restored);
	alert("Match", original == restored ? "yes" : "no");
}
```
