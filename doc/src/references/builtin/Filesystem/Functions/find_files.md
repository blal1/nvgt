# find_files
Returns all files matching a specified search pattern.

`string[]@ find_files(const string& in pattern);`

## Arguments:
* const string& in pattern: the search pattern that may include wildcards.

## Returns:
string[]@: an array of filenames matching the pattern, or an empty array if no matches are found.

## Remarks:
Wildcards are accepted in the search pattern:
* An asterisk (`*`) matches zero or more characters
* A question mark (`?`) matches exactly one character

This function only finds files, not directories. To find directories, use `find_directories()`.

The function accepts absolute or relative paths. If only a filename pattern is provided without a path, it searches in the current directory.

**Note:** The path should not end with a trailing slash or backslash.

## Example:
```nvgt
void main() {
	// Find all text files in the current directory
	string[]@ files = find_files("*.txt");
	
	for (uint i = 0; i < files.length(); i++) {
		screen_reader_speak(files[i], false);
	}
	
	// Find files in a specific directory
	string[]@ sounds = find_files("sounds/*.ogg");
	alert("Found", sounds.length() + " sound files");
}
```
