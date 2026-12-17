# double_to_bytes
Convert a double-precision floating-point number to its 8-byte binary representation.

`string double_to_bytes(double number);`

## Arguments:
* double number: the double value to convert.

## Returns:
string: an 8-byte string containing the binary representation of the double.

## Remarks:
This function converts a double to its IEEE 754 binary representation as an 8-byte string, using the native byte order of the system.

This is useful for binary serialization of floating-point numbers.

This function is the inverse of `bytes_to_double()`.

## Example:
```NVGT
void main() {
	double value = 123.456;
	string bytes = double_to_bytes(value);
	
	alert("Bytes length", bytes.length() + " bytes");
	alert("Hex representation", string_to_hex(bytes));
	
	// Round-trip
	double restored = bytes_to_double(bytes);
	alert("Restored value", restored);
}
```
