# is_private_use
Checks whether a string begins with a private use character.

`bool string::is_private_use() const;`

## Returns:
bool: true if the first character is in a private use area, false otherwise.

## Remarks:
Unicode never gives these characters a meaning, so that programs and fonts can use them for their own symbols. They are U+E000 to U+F8FF and nearly all characters from U+F0000 on. A screen reader usually can't say anything useful about them.

Only the first character of the string is examined. An empty string is treated like a string that begins with a null character, for which this returns false.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("A".is_private_use()); // false
	println("\uE000".is_private_use()); // true
}
```
