# fnmatch
Tests whether a filename matches a glob pattern.

`bool fnmatch(const string& in text, const string& in pattern);`

## Arguments:
* const string& in text: the text to test.
* const string& in pattern: the glob pattern to match against.

## Returns:
bool: true if the text matches the pattern, false otherwise.

## Remarks:
This function uses glob-style pattern matching:
* `*` matches zero or more characters
* `?` matches exactly one character
* `[...]` matches any character in the brackets
* `[!...]` matches any character not in the brackets

This is useful for filtering filenames or implementing custom search functionality without performing actual filesystem operations.

## Example:
```nvgt
void main() {
	// Test various patterns
	alert("Match", fnmatch("test.txt", "*.txt") ? "Yes" : "No");  // Yes
	alert("Match", fnmatch("test.txt", "test.*") ? "Yes" : "No");  // Yes
	alert("Match", fnmatch("test.txt", "*.ogg") ? "Yes" : "No");  // No
	alert("Match", fnmatch("file1.txt", "file?.txt") ? "Yes" : "No");  // Yes
}
```
