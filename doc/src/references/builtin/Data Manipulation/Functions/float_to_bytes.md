# float_to_bytes
Convert a single-precision floating-point number to its 4-byte binary representation.

`string float_to_bytes(float number);`

## Arguments:
* float number: the float value to convert.

## Returns:
string: a 4-byte string containing the binary representation of the float.

## Remarks:
This function converts a float to its IEEE 754 binary representation as a 4-byte string, using the native byte order of the system.

This is useful for binary serialization of floating-point numbers.

This function is the inverse of `bytes_to_float()`.

## Example:
```NVGT
void main() {
	float value = 42.5f;
	string bytes = float_to_bytes(value);
	
	alert("Bytes length", bytes.length() + " bytes");
	alert("Hex representation", string_to_hex(bytes));
	
	// Round-trip
	float restored = bytes_to_float(bytes);
	alert("Restored value", restored);
}
```
