# opIndex
Get or set a single byte of a string with square brackets.

1. `const string string::get_opIndex(uint index) const property;`
2. `void string::set_opIndex(uint index, const string&in value) property;`

## Arguments:
* uint index: the position, beginning at 0.
* const string&in value (2): the new character. Only the first byte of this string is used.

## Returns:
string (1): a string that contains the one byte at the given position.

## Remarks:
The exception "Out of range" is thrown if there is no such position. Negative numbers don't count from the end. Use `text.substr(-1)` to get the last character.

The result is a string and not a number. To get the number of a character, use the function character_to_ascii.

Characters outside of ASCII consist of several bytes in UTF-8, so a single index returns only a part of them.

## Example:
```NVGT
void main() {
	string text = "cat";
	text[0] = "b";
	alert("Text", text); // bat
	string spelled;
	for (uint i = 0; i < text.length(); i++) spelled += text[i] + " ";
	alert("Spelled", spelled); // b a t
}
```
