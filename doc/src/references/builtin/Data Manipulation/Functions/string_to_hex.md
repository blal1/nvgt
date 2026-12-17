# string_to_hex
Convert a string to its hexadecimal representation.

`string string_to_hex(const string&in binary);`

## Arguments:
* const string&in binary: the binary data to convert.

## Returns:
string: the hexadecimal representation of the input data.

## Remarks:
This function converts each byte of the input string into two hexadecimal characters. The output uses uppercase hexadecimal digits (A-F).

This is useful for displaying binary data in a human-readable format, or for transmitting binary data over text-only channels.

The output will be exactly twice the length of the input, as each byte becomes two hex characters.

This function is the inverse of `hex_to_string()`.

## Example:
```NVGT
void main() {
	// Convert string to hex
	string text = "Hello";
	string hex = string_to_hex(text);
	alert("Hex encoded", hex);
	
	// Convert binary data to hex for display
	string binary_data = random_bytes(16);
	alert("Random bytes (hex)", string_to_hex(binary_data));
}
```
