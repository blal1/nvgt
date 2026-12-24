# rekey
Change the key that the pack is encrypted with.

`bool sqlite_pack::rekey(const string&in key);`

## Arguments:
* const string&in key: the new key.

## Returns:
bool: true if the key was changed, false otherwise.

## Remarks:
The pack must be open for writing.

This method returns false if another connection has the same pack open, because the key can only be changed when no one else uses the file.

You can also use this to encrypt a pack that had no key.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite

void main() {
	sqlite_pack pack;
	pack.create("example.pack", "old key");
	pack.add_memory("a.txt", "Some text", true);
	if (pack.rekey("new key")) println("The key was changed.");
	pack.close();
	if (pack.open("example.pack", "new key")) println(pack.read_file("a.txt", 0, 9));
	pack.close();
	file_delete("example.pack");
}
```
