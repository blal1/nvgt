# string_recode
Convert a string from one character encoding to another.

`string string_recode(const string&in text, const string&in in_encoding, const string&in out_encoding, int&out error_count = void);`

## Arguments:
* const string&in text: the text to convert.
* const string&in in_encoding: the name of the input encoding (e.g., "UTF-8", "ISO-8859-1").
* const string&in out_encoding: the name of the output encoding.
* int&out error_count: optional output parameter that receives the number of conversion errors.

## Returns:
string: the converted string, or an empty string if the encoding names are invalid.

## Remarks:
This function converts text between different character encodings. Common encoding names include:
* "UTF-8" - Unicode UTF-8 encoding
* "UTF-16" - Unicode UTF-16 encoding
* "ISO-8859-1" (or "Latin-1") - Western European encoding
* "Windows-1252" - Windows Western European encoding
* "ASCII" - 7-bit ASCII

Characters that cannot be represented in the output encoding are replaced with a placeholder character, and the error_count parameter (if provided) is incremented.

If either encoding name is not recognized, the function returns an empty string and sets error_count to -1.

## Example:
```NVGT
void main() {
	// Convert UTF-8 to ISO-8859-1
	string utf8_text = "Caf\xC3\xA9"; // "Café" in UTF-8
	int errors;
	string latin1_text = string_recode(utf8_text, "UTF-8", "ISO-8859-1", errors);
	alert("Converted", latin1_text);
	alert("Errors", errors);
	
	// Convert back
	string restored = string_recode(latin1_text, "ISO-8859-1", "UTF-8", errors);
	alert("Restored", restored);
}
```
