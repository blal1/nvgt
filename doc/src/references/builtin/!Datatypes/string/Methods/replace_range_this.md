# replace_range_this
Replace a specified number of characters at the provided index with a new string, modifying the calling string.

`string& string::replace_range_this(uint start, int count, const string&in replacement);`

## Arguments:
* uint start: the position of the first character to replace.
* int count: The number of characters to replace.
* const string&in replacement: the string to insert.

## Returns:
string&: a reference to the calling string.

## Remarks:
The new text can be longer or shorter than the part that it replaces.

If fewer than count characters follow the start position, everything up to the end is replaced. If start is not inside of the string, or count is less than 1, the string stays as it is.

## Example:
```NVGT
void main() {
	string text = "I like cats a lot.";
	text.replace_range_this(7, 4, "parrots");
	alert("Text", text); // I like parrots a lot.
}
```
