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

The returned strings are only names, without the path that you gave. Add it back before you use them, as in the example. They are in no particular order, so sort the array if the order matters.

The search doesn't go into subdirectories. Hidden files, whose name starts with a dot, are included on Windows but not on the other platforms.

The path itself should not end with a slash or backslash: write `sounds/*`, not `sounds/`.

## Example:
```NVGT
void main() {
	directory_create("find_example");
	file_put_contents("find_example/one.txt", "The first file");
	file_put_contents("find_example/two.txt", "The second file");
	string[]@ names = find_files("find_example/*.txt");
	names.sort_ascending();
	for (uint i = 0; i < names.length(); i++) alert(names[i], file_get_contents("find_example/" + names[i]));
	directory_delete("find_example");
}
```
