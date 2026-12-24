# add_file, add_directory, add_memory, add_stream
Add files to the pack.

1. `bool sqlite_pack::add_file(const string&in disc_filename, const string&in pack_filename, bool allow_replace = false);`
2. `bool sqlite_pack::add_directory(const string&in dir, const bool allow_replace = false);`
3. `bool sqlite_pack::add_memory(const string&in pack_filename, const string&in data, bool allow_replace = false);`
4. `bool sqlite_pack::add_stream(const string&in internal_name, datastream@+ ds, const bool allow_replace = false);`

## Arguments:
* const string&in disc_filename: the path of a file on the disk.
* const string&in pack_filename, const string&in internal_name: the name that the file gets in the pack.
* const string&in dir: the path of a directory on the disk.
* const string&in data: the contents of the new file.
* datastream@+ ds: a stream to read the contents from. It is read from its beginning to its end, whatever its current position is.
* bool allow_replace = false: whether a file of the same name in the pack is replaced.

## Returns:
bool: true on success, false if a file or stream could not be opened, or if the name is taken and allow_replace is false.

## Remarks:
The pack must be open for writing. If the data can't be read or written completely, an exception is thrown.

`add_directory()` also adds the files in all directories below the given one. The names in the pack are the paths beginning with the directory as you gave it, with forward slashes, for example `sounds/steps/grass1.ogg`. Either all of the files are added or none, so if one of them exists in the pack and allow_replace is false, nothing changes.

`add_memory()` returns false if the data is empty.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite

void main() {
	directory_create("sounds/steps");
	file_put_contents("sounds/step.txt", "A file");
	file_put_contents("sounds/steps/grass.txt", "Another file");
	sqlite_pack pack;
	pack.create("sounds.pack");
	pack.add_directory("sounds", true);
	pack.add_memory("version.txt", "1.0", true);
	string[]@ files = pack.list_files();
	for (uint i = 0; i < files.length(); i++) println(files[i] + ": " + pack.get_file_size(files[i]) + " bytes");
	pack.close();
	file_delete("sounds.pack");
	directory_delete("sounds", true);
}
```
