# is_surrogate
Checks whether a string begins with a surrogate.

`bool string::is_surrogate() const;`

## Returns:
bool: always false in practice, see remarks.

## Remarks:
Surrogates are the numbers U+D800 to U+DFFF. UTF-16 uses pairs of them to represent the characters above U+FFFF, and they are not allowed in UTF-8.

The plugin replaces invalid UTF-8 with the replacement character U+FFFD before it looks at a character. That is why this always returns false, whatever the string contains. To find out whether a string is valid, use is_valid_unicode().

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	string text = "\xED\xA0\x80"; // A surrogate, wrongly encoded in UTF-8.
	println(text.is_surrogate()); // false
	println(text.is_valid_unicode()); // false
}
```
