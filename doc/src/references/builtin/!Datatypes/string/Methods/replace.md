# replace
Try to find any occurrences of a particular string, and replace them with a substitution in a given string object, returning a new string.

`string string::replace(const string&in search, const string&in replacement, bool replace_all = true, uint offset = 0) const;`

## Arguments:
* const string&in search: the string to search for.
* const string&in replacement: the string to replace the search text with (if found).
* bool replace_all = true: whether or not all occurrences should be replaced, or only the first one.
* uint offset = 0: the position at which to start searching. Everything before it is left alone.

## Returns:
string: a copy of the string with the replacements applied.

## Remarks:
The search is case-sensitive. The inserted text isn't searched again, so a replacement may contain the text that is searched for.

## Example:
```NVGT
void main() {
	string text = "red door, red key";
	alert("All", text.replace("red", "blue")); // blue door, blue key
	alert("First", text.replace("red", "blue", false)); // blue door, red key
	alert("Deleted", text.replace("red ", "")); // door, key
}
```
