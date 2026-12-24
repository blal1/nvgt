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

The returned strings are only names, without the path that you gave. Add it back before you use them, as in the example. They are in no particular order, so sort the array if the order matters.

The search doesn't go into subdirectories. Hidden directories, whose name starts with a dot, are included on Windows but not on the other platforms.

The path itself should not end with a slash or backslash: write `sounds/*`, not `sounds/`.

## Example:
```NVGT
void main() {
	directory_create("find_example/forest");
	directory_create("find_example/cave");
	string[]@ levels = find_directories("find_example/*");
	levels.sort_ascending();
	for (uint i = 0; i < levels.length(); i++) alert("Level", levels[i] + " is in find_example/" + levels[i]); // Displays cave, then forest.
	directory_delete("find_example");
}
```
