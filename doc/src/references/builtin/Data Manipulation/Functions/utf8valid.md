# utf8valid
Check if a string contains valid UTF-8 encoded text.

`bool utf8valid(const string&in text, bool ban_ascii_special = true);`

## Arguments:
* const string&in text: the string to validate.
* bool ban_ascii_special = true: if true (default), also reject ASCII control characters (0-31 and 127).

## Returns:
bool: true if the string is valid UTF-8, false otherwise.

## Remarks:
This function checks that all byte sequences in the string conform to the UTF-8 encoding standard. This includes:
* Proper multi-byte sequence structure
* No invalid byte values
* No overlong encodings
* No surrogate pairs (which are invalid in UTF-8)

When ban_ascii_special is true (the default), the function also rejects ASCII control characters (bytes 0-31 and 127) which are generally not printable. Set this to false if you need to allow strings containing tabs, newlines, or other control characters.

This function is useful for validating user input or data received from external sources before processing it as UTF-8 text.

## Example:
```NVGT
void main() {
	// Valid UTF-8
	bool valid1 = utf8valid("Hello, World!");
	alert("ASCII text", valid1 ? "valid" : "invalid");
	
	// Valid UTF-8 with multibyte characters
	bool valid2 = utf8valid("\xE4\xB8\x96\xE7\x95\x8C"); // "世界"
	alert("Chinese text", valid2 ? "valid" : "invalid");
	
	// Invalid UTF-8 (truncated sequence)
	bool valid3 = utf8valid("\xE4\xB8"); // Incomplete 3-byte sequence
	alert("Truncated sequence", valid3 ? "valid" : "invalid");
	
	// String with control characters
	string with_newline = "Hello\nWorld";
	alert("With newline (strict)", utf8valid(with_newline, true) ? "valid" : "invalid");
	alert("With newline (lenient)", utf8valid(with_newline, false) ? "valid" : "invalid");
}
```
