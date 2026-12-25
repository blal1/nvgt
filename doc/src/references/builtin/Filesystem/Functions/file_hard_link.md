# file_hard_link
Creates a hard link to an existing file.

`bool file_hard_link(const string& in source, const string& in destination);`

## Arguments:
* const string& in source: the path to the existing file.
* const string& in destination: the path for the new hard link.

## Returns:
bool: true if the hard link was created successfully, false otherwise.

## Remarks:
A hard link is an additional directory entry that points to the same underlying file data. Both the original filename and the hard link refer to the same file content, and changes made through either name affect the same data.

Hard links have several characteristics:
* They can only be created for files, not directories
* The source and destination must be on the same filesystem
* Deleting one link does not affect other links to the same data
* The file data is only deleted when all hard links are removed

This function may fail if the filesystem doesn't support hard links, if you lack permissions, or if the paths are on different filesystems.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	file_put_contents("link_example_1.txt", "original");
	if (file_hard_link("link_example_1.txt", "link_example_2.txt")) {
		file_put_contents("link_example_1.txt", "changed");
		alert("Other name", file_get_contents("link_example_2.txt")); // Displays "changed", since both names are the same file.
		file_delete("link_example_2.txt");
	} else {
		alert("Error", "Could not create the hard link.");
	}
	file_delete("link_example_1.txt");
}
```
