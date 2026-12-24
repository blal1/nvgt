# find_last_of
Find the last character that is in a given list of characters.

`int string::find_last_of(const string&in search, int start = -1) const;`

## Arguments:
* const string&in search: the characters to look for.
* int start = -1: the position to start from, searching backwards. By default, the search begins at the end of the string.

## Returns:
int: the position of the character that was found, or -1 if there is none.

## Remarks:
While find and rfind look for a whole string, this method stops at any single one of the given characters.

The characters are compared byte by byte. Characters outside of ASCII consist of several bytes and don't work reliably here.

## Example:
```NVGT
void main() {
	string path = "C:\\games/sounds\\step.ogg";
	int slash = path.find_last_of("/\\"); // Finds either kind of slash.
	alert("File name", path.substr(slash + 1)); // step.ogg
}
```
