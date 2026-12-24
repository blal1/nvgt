# file_exists, get_file_size, get_file_name, list_files
Get information about the files in the pack.

1. `bool sqlite_pack::file_exists(const string&in pack_filename);`
2. `uint sqlite_pack::get_file_size(const string&in pack_filename);`
3. `string sqlite_pack::get_file_name(const int64 index);`
4. `string[]@ sqlite_pack::list_files();`

## Returns:
1. bool: true if the pack contains the file.
2. uint: the size of the file in bytes, or 0 if it doesn't exist.
3. string: the name of the file, or an empty string if there is none with this index.
4. string[]@: the names of all files, in no particular order.

## Remarks:
The index of `get_file_name()` is the number that the database gave to the file. It begins at 1, and there can be gaps, for example after files were deleted. Use `list_files()` if you want to go through all files.
