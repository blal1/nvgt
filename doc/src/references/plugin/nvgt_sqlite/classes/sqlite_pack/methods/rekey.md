# rekey
Change the key that the pack is encrypted with.

`bool sqlite_pack::rekey(const string&in key);`

## Arguments:
* const string&in key: the new key.

## Returns:
bool: true if the key was changed, false otherwise.

## Remarks:
This doesn't work at this time and always returns false. To change the key, create a second pack with the new key and copy the files to it.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite

void main() {
	sqlite_pack old_pack, new_pack;
	old_pack.create("old.pack", "old key");
	old_pack.add_memory("a.txt", "Some text", true);
	new_pack.create("new.pack", "new key");
	string[]@ files = old_pack.list_files();
	for (uint i = 0; i < files.length(); i++)
		new_pack.add_memory(files[i], old_pack.read_file(files[i], 0, old_pack.get_file_size(files[i])), true);
	println("Files copied: " + new_pack.file_count);
	old_pack.close();
	new_pack.close();
	file_delete("old.pack");
	file_delete("new.pack");
}
```
