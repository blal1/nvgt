# file_delete
Deletes a file.

`bool file_delete(const string&in path);`

## Arguments:
* const string&in path: the path of the file to delete.

## Returns:
bool: true if the file was deleted, false otherwise, for example if it doesn't exist or is in use.

## Remarks:
The file is deleted for good, it doesn't go to the recycle bin. If the path is that of an empty directory, that directory is deleted. A file that your script has open can't be deleted on Windows, so close it first.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	file_put_contents("delete_example.txt", "something");
	alert("Deleted", file_delete("delete_example.txt") ? "yes" : "no"); // Displays yes.
	alert("Deleted", file_delete("delete_example.txt") ? "yes" : "no"); // Displays no, because it is already gone.
}
```
