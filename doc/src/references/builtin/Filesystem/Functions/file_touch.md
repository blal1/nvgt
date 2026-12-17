# file_touch
Updates the modification time of a file.

`bool file_touch(const string& in path, const timestamp& in new_time = timestamp());`

## Arguments:
* const string& in path: the path to the file.
* const timestamp& in new_time = timestamp(): the new modification time. Defaults to the current time.

## Returns:
bool: true if the modification time was updated successfully, false otherwise.

## Remarks:
This function is similar to the Unix `touch` command, but it only updates the modification timestamp - it does not create the file if it doesn't exist.

The file must already exist for this function to succeed. To create a file if it doesn't exist, use a file stream or `file_put_contents()` first.

## Example:
```nvgt
void main() {
	// Update file's modification time to now
	if (file_touch("myfile.txt")) {
		alert("Success", "File timestamp updated");
	}
	
	// Set to a specific time
	timestamp t;
	t = timestamp();  // Current time
	file_touch("myfile.txt", t);
}
```
