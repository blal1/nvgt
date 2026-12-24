# get_file
Open a file of the pack as a stream.

`datastream@ sqlite_pack::get_file(const string&in file_name, const bool rw = false);`

## Arguments:
* const string&in file_name: the name of the file in the pack.
* const bool rw = false: whether the stream should be writable. Leave this false, see remarks.

## Returns:
datastream@: a stream to read the file from.

## Remarks:
If the file doesn't exist, this throws an exception.

Close the stream before you close the pack.

Don't write to the stream. At this time, this crashes your program. To change a file, give `add_memory()` the new contents, with allow_replace set to true.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite

void main() {
	sqlite_pack pack;
	pack.create("example.pack");
	pack.add_memory("levels.txt", "forest cave castle", true);
	datastream@ stream = pack.get_file("levels.txt");
	println(stream.read(6));
	stream.close();
	pack.close();
	file_delete("example.pack");
}
```
