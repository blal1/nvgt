# find_last_not_of
Find the last character that is not in a given list of characters.

`int string::find_last_not_of(const string&in search, int start = -1) const;`

## Arguments:
* const string&in search: the characters to skip.
* int start = -1: the position to start from, searching backwards. By default, the search begins at the end of the string.

## Returns:
int: the position of the character that was found, or -1 if there is none.

## Remarks:
This is useful for skipping unwanted characters, or for finding out whether a string contains anything other than the allowed characters.

The characters are compared byte by byte. Characters outside of ASCII consist of several bytes and don't work reliably here.

## Example:
```NVGT
void main() {
	string text = "What?!...";
	int end = text.find_last_not_of("?!."); // 3
	alert("Without punctuation", text.substr(0, end + 1)); // What
}
```
