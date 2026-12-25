# string_recode
Convert a string from one character encoding to another.

`string string_recode(const string&in text, const string&in in_encoding, const string&in out_encoding, int&out error_count = void);`

## Arguments:
* const string&in text: the text to convert.
* const string&in in_encoding: the name of the input encoding (e.g., "UTF-8", "ISO-8859-1").
* const string&in out_encoding: the name of the output encoding.
* int&out error_count = void: optional output parameter that receives the number of conversion errors.

## Returns:
string: the converted string, or an empty string if the encoding names are invalid.

## Remarks:
This function converts text between different character encodings. Common encoding names include:
* "UTF-8" - Unicode UTF-8 encoding
* "UTF-16" - Unicode UTF-16 encoding
* "ISO-8859-1" (or "Latin1") - Western European encoding
* "Windows-1252" - Windows Western European encoding
* "ASCII" - 7-bit ASCII
* "UTF-32" - 4 bytes for each character

"UTF-16" and "UTF-32" use the native byte order, and no byte order mark is added. There are no separate names for the big-endian and little-endian versions.

Characters that cannot be represented in the output encoding are replaced with a question mark. The error_count argument counts them, as well as the places where the input itself is not valid in its encoding. If it is 0, the text was converted without any loss.

If either encoding name is not recognized, the function returns an empty string and sets error_count to -1.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	// Convert UTF-8 to ISO-8859-1
	string utf8_text = "Caf\xC3\xA9"; // "Café" in UTF-8
	int errors;
	string latin1_text = string_recode(utf8_text, "UTF-8", "ISO-8859-1", errors);
	alert("Converted", string_to_hex(latin1_text)); // Displays 436166e9: the last letter now takes a single byte.
	alert("Errors", errors);

	// Convert back
	string restored = string_recode(latin1_text, "ISO-8859-1", "UTF-8", errors);
	alert("Restored", restored);
}
```
