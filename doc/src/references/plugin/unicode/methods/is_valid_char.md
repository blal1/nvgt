# is_valid_char
Checks whether the number of the first character in a string is within the range of Unicode.

`bool string::is_valid_char() const;`

## Returns:
bool: always true in practice, see remarks.

## Remarks:
The range is U+0000 to U+10FFFF. Reserved numbers and noncharacters are within it, so this also returns true for them.

The plugin replaces invalid UTF-8 with the replacement character U+FFFD before it looks at a character. That is why this always returns true, whatever the string contains. To find out whether a string is valid, use is_valid_unicode().

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("A".is_valid_char()); // true
	println("\uFFFE".is_valid_char()); // true, even though this is a noncharacter
	println("\xFF".is_valid_char()); // true
	println("\xFF".is_valid_unicode()); // false
}
```
