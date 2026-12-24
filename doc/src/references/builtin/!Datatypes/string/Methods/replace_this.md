# replace_this
Try to find any occurrences of a particular string, and replace them with a substitution in a given string object, modifying the calling string.

`string& string::replace_this(const string&in search, const string&in replacement, bool replace_all = true, uint offset = 0);`

## Arguments:
* const string&in search: the string to search for.
* const string&in replacement: the string to replace the search text with (if found).
* bool replace_all = true: whether or not all occurrences should be replaced, or only the first one.
* uint offset = 0: the position at which to start searching. Everything before it is left alone.

## Returns:
string&: a reference to the calling string.

## Remarks:
The search is case-sensitive. The inserted text isn't searched again, so a replacement may contain the text that is searched for.

## Example:
```NVGT
void main() {
	string text = "red door, red key";
	text.replace_this("red", "blue");
	alert("Text", text); // blue door, blue key
}
```
