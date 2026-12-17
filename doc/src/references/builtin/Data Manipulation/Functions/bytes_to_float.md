# bytes_to_float
Convert a 4-byte string to a single-precision floating-point number.

`float bytes_to_float(const string&in data);`

## Arguments:
* const string&in data: a 4-byte string containing the binary representation of a float.

## Returns:
float: the float value represented by the bytes, or 0.0 if the string is not exactly 4 bytes.

## Remarks:
This function interprets the 4 bytes of the input string as the IEEE 754 binary representation of a single-precision floating-point number, using the native byte order of the system.

The input string must be exactly 4 bytes long. If it is any other length, the function returns 0.0.

This function is the inverse of `float_to_bytes()`.

## Example:
```NVGT
void main() {
	float original = 3.14159f;
	
	// Convert to bytes
	string bytes = float_to_bytes(original);
	alert("Bytes length", bytes.length());
	
	// Convert back
	float restored = bytes_to_float(bytes);
	alert("Restored", restored);
}
```
