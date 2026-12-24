# delete_file, rename_file, clear, allocate_file
Change what the pack contains.

1. `bool sqlite_pack::delete_file(const string&in pack_filename);`
2. `bool sqlite_pack::rename_file(const string&in old, const string&in new_);`
3. `void sqlite_pack::clear();`
4. `void sqlite_pack::allocate_file(const string&in file_name, const int64 size, const bool allow_replace = false);`

## Remarks:
The pack must be open for writing.

`delete_file()` removes one file, and `clear()` removes all of them.

`rename_file()` throws an exception if there is a file with the new name already.

`allocate_file()` adds a file that consists of the given number of zero bytes. It throws an exception if the name is taken and allow_replace is false. It is meant to be filled through a stream afterwards, which doesn't work at this time, see `get_file()`.
