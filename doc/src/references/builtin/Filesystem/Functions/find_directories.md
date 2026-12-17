# find_directories
Returns all directories matching a specified search pattern.

`string[]@ find_directories(const string& in pattern);`

## Arguments:
* const string& in pattern: the search pattern that may include wildcards.

## Returns:
string[]@: an array of directory names matching the pattern, or an empty array if no matches are found.

## Remarks:
Wildcards are accepted in the search pattern:
* An asterisk (`*`) matches zero or more characters
* A question mark (`?`) matches exactly one character

This function only finds directories, not files. To find files, use `find_files()`.

The function accepts absolute or relative paths. The special entries `.` (current directory) and `..` (parent directory) are excluded from results.

**Note:** The path should not end with a trailing slash or backslash.

## Example:
```nvgt
void main() {
	// Find all directories in the current folder
	string[]@ dirs = find_directories("*");
	
	for (uint i = 0; i < dirs.length(); i++) {
		screen_reader_speak(dirs[i], false);
	}
	
	// Find directories matching a pattern
	string[]@ levels = find_directories("level_*");
	alert("Found", levels.length() + " level directories");
}
```
