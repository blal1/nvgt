# find_first_not_of
Find the first character that is not in a given list of characters.

`int string::find_first_not_of(const string&in search, uint start = 0) const;`

## Arguments:
* const string&in search: the characters to skip.
* uint start = 0: the position to start searching from.

## Returns:
int: the position of the character that was found, or -1 if there is none.

## Remarks:
This is useful for skipping unwanted characters, or for finding out whether a string contains anything other than the allowed characters.

The characters are compared byte by byte. Characters outside of ASCII consist of several bytes and don't work reliably here.

## Example:
```NVGT
void main() {
	string text = "   indented";
	int start = text.find_first_not_of(" \t"); // 3
	alert("Text without the indentation", text.substr(start));
}
```
