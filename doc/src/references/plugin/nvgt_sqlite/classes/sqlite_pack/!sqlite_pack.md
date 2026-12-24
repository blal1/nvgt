# sqlite_pack
A pack file that is stored as an SQLite database.

`sqlite_pack();`

## Remarks:
A pack holds many files, such as the sounds of your game, in a single one. This class does the same job as the `pack_file` class that is built into NVGT, with these differences:

* Files can be added, replaced, renamed and deleted at any time, without creating the whole pack again.
* The whole pack can be encrypted, by giving a key when you create it.
* You can search for files, and run SQL on the pack.
* Your game must be distributed with the nvgt_sqlite plugin.

An object of this class can be used wherever NVGT accepts a pack, for example in the methods of the `sound` class. If you have a `pack_interface@`, use `cast<sqlite_pack@>` to get the sqlite_pack back.

Names of files in a pack are case-sensitive text. A slash in a name has no special meaning, but makes it easy to keep the names of a directory.

If the filename that you give to `create()` is ":memory:", the pack is kept in memory and is lost when you close it. Such a pack can't be used for playing sounds, as these open the file of the pack again. Most methods throw an exception if no pack is open.

In the database, the files are in a table called pack_files with the columns file_name and data.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite

void main() {
	sqlite_pack pack;
	if (!pack.create("example.pack", "secret key")) {
		println("The pack could not be created.");
		return;
	}
	pack.add_memory("greeting.txt", "Hello from the pack!", true);
	pack.close();
	if (!pack.open("example.pack", "secret key")) {
		println("The pack could not be opened.");
		return;
	}
	println(pack.read_file("greeting.txt", 0, pack.get_file_size("greeting.txt")));
	pack.close();
	file_delete("example.pack");
}
```
