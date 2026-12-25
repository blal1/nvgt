# match
Determine if a string matches the whole regular expression.

1. `bool regexp::match(const string&in text, uint64 offset = 0) const;`
2. `bool regexp::match(const string&in text, uint64 offset, int options) const;`

## Arguments:
* const string&in text: the string to check.
* uint64 offset = 0: the position in bytes at which to start.
* int options (2): any combination of the values of the regexp_options enum that are marked with match.

## Returns:
bool: true if the string matches, false if not.

## Remarks:
An exception is thrown if the offset is greater than the length of the text.

Everything from the offset to the end of the string must match, not only a part of it. To know whether the pattern appears somewhere in a text, use extract and check that the result isn't empty, or use the regexp_search function.

## Example:
```NVGT
void main() {
	regexp number("[0-9]+");
	alert("123", number.match("123") ? "matches" : "does not match"); // Displays "matches".
	alert("room 123", number.match("room 123") ? "matches" : "does not match"); // Displays "does not match".
	alert("room 123 from position 5", number.match("room 123", 5) ? "matches" : "does not match"); // Displays "matches".
}
```
