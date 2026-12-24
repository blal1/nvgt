# is_control
Checks whether a string begins with a control character.

`bool string::is_control() const;`

## Returns:
bool: true if the first character is a control character, false otherwise.

## Remarks:
Control characters are the characters from 0 to 31, among them the tab and line breaks, and those from 127 to 159.

Only the first character of the string is examined. An empty string is treated like a string that begins with a null character, for which this returns true.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("\t".is_control()); // true
	println("\n".is_control()); // true
	println(" ".is_control()); // false
	println("A".is_control()); // false
}
```
