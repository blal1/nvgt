# get_file
Open a file of the pack as a stream.

`datastream@ sqlite_pack::get_file(const string&in file_name, const bool rw = false);`

## Arguments:
* const string&in file_name: the name of the file in the pack.
* const bool rw = false: whether the stream should be writable. The pack must be open for writing in this case.

## Returns:
datastream@: a stream to read the file from, and to write to it if rw is true.

## Remarks:
If the file doesn't exist, this throws an exception.

Close the stream before you close the pack.

Writing replaces bytes that are there already, and can't make the file longer. To fill a new file through a stream, create it with `allocate_file()` first. To give a file entirely new contents, it is simpler to call `add_memory()` with allow_replace set to true.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite

void main() {
	sqlite_pack pack;
	pack.create("example.pack");
	pack.add_memory("levels.txt", "forest cave castle", true);
	// Replace the first word with one of the same length.
	datastream@ stream = pack.get_file("levels.txt", true);
	stream.write("desert");
	stream.close();
	@stream = pack.get_file("levels.txt");
	println(stream.read()); // desert cave castle
	stream.close();
	pack.close();
	file_delete("example.pack");
}
```
