# is_noncharacter
Checks whether a string begins with a noncharacter.

`bool string::is_noncharacter() const;`

## Returns:
bool: true if the first character is a noncharacter, false otherwise.

## Remarks:
Noncharacters are 66 numbers that Unicode promises to never assign to a character. A program can use them internally, but they shouldn't appear in text that is exchanged with others. They are U+FDD0 to U+FDEF, and all numbers that end with FFFE or FFFF.

Only the first character of the string is examined. An empty string is treated like a string that begins with a null character, for which this returns false.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("A".is_noncharacter()); // false
	println("\uFFFE".is_noncharacter()); // true
}
```
