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
* The destination already exists. This function never replaces a file: delete the old one first if this is what you want.

A directory can be moved or renamed in the same way.

For copying a file while keeping the original, use `file_copy()` instead.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	// Save a game safely: the previous save is only replaced once the new one is complete.
	file_put_contents("move_example.sav", "old save");
	if (!file_put_contents("move_example.tmp", "new save")) {
		alert("Error", "The game could not be saved. The previous save was kept.");
		return;
	}
	file_delete("move_example.sav");
	file_move("move_example.tmp", "move_example.sav");
	alert("Saved", file_get_contents("move_example.sav")); // Displays "new save".
	file_delete("move_example.sav");
}
```
