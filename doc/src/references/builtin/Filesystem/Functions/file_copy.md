# file_copy
Copies a file from one location to another.

`bool file_copy(const string&in source, const string&in destination, bool overwrite);`

## Arguments:
* const string&in source: the path of the file to copy.
* const string&in destination: the path of the copy, including its filename.
* bool overwrite: what to do if the destination already exists: true to replace it, false to leave it alone and fail.

## Returns:
bool: true if the file was copied, false otherwise.

## Remarks:
Unlike in BGT, the third argument is required. The directory of the destination must exist.

If the source is a directory, it is copied with everything in it.

The function returns when the copy is complete, and your game waits meanwhile. The page Files and Streams in Depth shows how to copy a big file in small pieces and to announce the progress.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	file_put_contents("copy_example.txt", "version 1");
	alert("First copy", file_copy("copy_example.txt", "copy_example.bak", false) ? "worked" : "failed"); // Displays "worked".
	alert("Second copy", file_copy("copy_example.txt", "copy_example.bak", false) ? "worked" : "failed"); // Displays "failed", since the copy exists now.
	file_delete("copy_example.txt");
	file_delete("copy_example.bak");
}
```
