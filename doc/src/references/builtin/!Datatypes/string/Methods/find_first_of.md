# find_first_of
Find the first character that is in a given list of characters.

`int string::find_first_of(const string&in search, uint start = 0) const;`

## Arguments:
* const string&in search: the characters to look for.
* uint start = 0: the position to start searching from.

## Returns:
int: the position of the character that was found, or -1 if there is none.

## Remarks:
While find and rfind look for a whole string, this method stops at any single one of the given characters.

The characters are compared byte by byte. Characters outside of ASCII consist of several bytes and don't work reliably here.

## Example:
```NVGT
void main() {
	string text = "sword,lamp;rope";
	int separator = text.find_first_of(",;"); // 5
	alert("First item", text.substr(0, separator)); // sword
}
```
