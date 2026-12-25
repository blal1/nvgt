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

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	file_put_contents("touch_example.txt", "something");
	timestamp yesterday = timestamp() - 24 * 60 * 60 * int64(1000000); // Timestamps count in microseconds.
	if (file_touch("touch_example.txt", yesterday)) {
		datetime dt = file_get_date_modified("touch_example.txt");
		alert("Modified on", dt.year + "-" + dt.month + "-" + dt.day);
	}
	file_delete("touch_example.txt");
}
```
