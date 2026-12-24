# read_file
Read a file of the pack, or a part of it, into a string.

`string sqlite_pack::read_file(const string&in pack_filename, const uint offset_in_file, const uint read_byte_count);`

## Arguments:
* const string&in pack_filename: the name of the file in the pack.
* const uint offset_in_file: the position in the file to begin at. The first byte is 0.
* const uint read_byte_count: how many bytes to read. Use `get_file_size()` to read the whole file.

## Returns:
string: the data. If you ask for more than there is after the offset, this is an empty string rather than the rest of the file.
