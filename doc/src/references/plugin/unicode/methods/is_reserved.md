# is_reserved
Checks whether a string begins with a character number that has not been assigned yet.

`bool string::is_reserved() const;`

## Returns:
bool: true if the first character is reserved, false otherwise.

## Remarks:
Reserved numbers may be given to a character in a later version of Unicode, so this depends on the version that the plugin was built with. Noncharacters, which will never be assigned, are not reserved, see is_noncharacter().

Only the first character of the string is examined. An empty string is treated like a string that begins with a null character, for which this returns false.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("A".is_reserved()); // false
	println("\u0378".is_reserved()); // true
}
```
