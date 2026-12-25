# read_file
Get the contents of a file contained in a pack, or a part of them.

`string pack::read_file(const string&in pack_filename, uint offset_in_file, uint read_byte_count);`

## Arguments:
* const string&in pack_filename: the name of the file to be read.
* uint offset_in_file: the position in the file to begin reading from, where 0 is its beginning. Do not confuse this with the result of `pack::get_file_offset()`.
* uint read_byte_count: the number of bytes to read. Use `pack::get_file_size()` to read the entire file.

## Returns:
string: the data. It is shorter than requested if the file ends earlier, and empty if the file does not exist.

## Remarks:
The pack must be open in read mode.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
#pragma namespace sound new_audio
#pragma plugin legacy_sound

void main() {
	pack p;
	if (!p.open("data.dat")) {
		alert("Error", "Could not open data.dat");
		return;
	}
	string text = p.read_file("story.txt", 0, p.get_file_size("story.txt"));
	alert("Story", text);
}
```
