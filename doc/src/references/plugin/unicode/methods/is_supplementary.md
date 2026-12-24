# is_supplementary
Checks whether a string begins with a character that has a number above U+FFFF.

`bool string::is_supplementary() const;`

## Returns:
bool: true if the first character is above U+FFFF, false otherwise.

## Remarks:
Most emojis, historic scripts and rare Chinese characters are up there. They take 4 bytes in an NVGT string, and 2 units in UTF-16, which can matter if you exchange text with a program that uses that encoding.

Only the first character of the string is examined. An empty string is treated like a string that begins with a null character, for which this returns false.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("A".is_supplementary()); // false
	println("\U0001F600".is_supplementary()); // true, a grinning face
}
```
