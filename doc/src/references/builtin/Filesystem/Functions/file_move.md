# file_move
Moves or renames a file.

`bool file_move(const string& in source, const string& in destination);`

## Arguments:
* const string& in source: the current path of the file.
* const string& in destination: the new path for the file.

## Returns:
bool: true if the file was moved successfully, false otherwise.

## Remarks:
This function can be used to rename a file (if source and destination are in the same directory) or to move it to a different location.

The operation may fail if:
* The source file doesn't exist
* You lack permissions to read the source or write to the destination
* The destination already exists
* Moving across different filesystems (some implementations may not support this)

For copying a file while keeping the original, use `file_copy()` instead.

## Example:
```nvgt
void main() {
	// Rename a file
	if (file_move("old_name.txt", "new_name.txt")) {
		alert("Success", "File renamed");
	}
	
	// Move to a different directory
	if (file_move("file.txt", "backup/file.txt")) {
		alert("Success", "File moved to backup");
	}
}
```
