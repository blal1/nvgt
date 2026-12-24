# replace_range
Replace a specified number of characters at the provided index with a new string.

`string string::replace_range(uint start, int count, const string&in replacement) const;`

## Arguments:
* uint start: the position of the first character to replace.
* int count: The number of characters to replace.
* const string&in replacement: the string to insert.

## Returns:
string: a copy of the string with the replacement applied.

## Remarks:
The new text can be longer or shorter than the part that it replaces.

If fewer than count characters follow the start position, everything up to the end is replaced. If start is not inside of the string, or count is less than 1, the string stays as it is.

## Example:
```NVGT
void main() {
	string text = "I like cats a lot.";
	alert("Text", text.replace_range(7, 4, "parrots")); // I like parrots a lot.
}
```
