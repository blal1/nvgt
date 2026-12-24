# hex_to_string
Convert a hexadecimal string to its binary representation.

`string hex_to_string(const string&in hex);`

## Arguments:
* const string&in hex: a string of hexadecimal digits (0-9, A-F, a-f). Spaces and line breaks are ignored.

## Returns:
string: the binary data represented by the hexadecimal string, or an empty string on error.

## Remarks:
This function converts a string of hexadecimal digits into the binary data they represent. Each pair of hex digits becomes one byte in the output.

Both uppercase and lowercase letters are accepted. If the number of digits is odd, the last digit is ignored, so check the length yourself if this would be an error.

If the input contains invalid characters (anything other than 0-9, A-F, or a-f), the function returns an empty string.

This function is the inverse of `string_to_hex()`.

## Example:
```NVGT
void main() {
	// Convert hex to string
	string hex = "48656c6c6f"; // "Hello" in hex
	string text = hex_to_string(hex);
	alert("Decoded", text);

	// Round-trip test
	string original = "NVGT";
	string encoded = string_to_hex(original);
	string decoded = hex_to_string(encoded);
	alert("Round-trip", original == decoded ? "success" : "failed");
}
```
