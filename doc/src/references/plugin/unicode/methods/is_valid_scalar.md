# is_valid_scalar
Checks whether the first character of a string is a Unicode scalar value.

`bool string::is_valid_scalar() const;`

## Returns:
bool: always true in practice, see remarks.

## Remarks:
Scalar values are all numbers from U+0000 to U+10FFFF except for the surrogates, see is_surrogate(). These are the ones that can be encoded in UTF-8.

The plugin replaces invalid UTF-8 with the replacement character U+FFFD before it looks at a character. That is why this always returns true, whatever the string contains. To find out whether a string is valid, use is_valid_unicode().

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("A".is_valid_scalar()); // true
	println("\xFF".is_valid_scalar()); // true
	println("\xFF".is_valid_unicode()); // false
}
```
