# directory_delete
Deletes a directory, by default with everything in it.

`bool directory_delete(const string&in path, bool recursive = true);`

## Arguments:
* const string&in path: the directory to delete.
* bool recursive = true: whether to also delete the files and directories that it contains.

## Returns:
bool: true if the directory was deleted, false otherwise, for example if it doesn't exist or if one of its files is in use.

## Remarks:
Be careful: unless you pass false as the second argument, all the files and subdirectories are deleted without any question, and they don't go to the recycle bin. Never pass a path that you didn't build yourself, and make sure that it isn't empty or shorter than you expect.

With false, the function only deletes the directory if it is empty, and returns false otherwise. This is the safe choice when there should be nothing left in it.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	directory_create("delete_example");
	file_put_contents("delete_example/file.txt", "something");
	alert("Without its contents", directory_delete("delete_example", false) ? "deleted" : "not deleted"); // Displays "not deleted", as it isn't empty.
	alert("With its contents", directory_delete("delete_example") ? "deleted" : "not deleted"); // Displays "deleted".
}
```
