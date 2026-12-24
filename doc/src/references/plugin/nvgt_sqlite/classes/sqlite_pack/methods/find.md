# find
Search for files by name.

`string[]@ sqlite_pack::find(const string&in what, const sqlite_pack_find_mode mode = SQLITE_PACK_FIND_MODE_LIKE);`

## Arguments:
* const string&in what: the pattern that the whole name must match.
* const sqlite_pack_find_mode mode = SQLITE_PACK_FIND_MODE_LIKE: the kind of pattern, see the `sqlite_pack_find_mode` enum.

## Returns:
string[]@: the names of the files that match.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite

void main() {
	sqlite_pack pack;
	pack.create("example.pack");
	pack.add_memory("steps/grass1.ogg", "data", true);
	pack.add_memory("steps/grass2.ogg", "data", true);
	pack.add_memory("steps/stone1.ogg", "data", true);
	println(pack.find("steps/grass%").length() + " grass sounds");
	println(pack.find("steps/*1.ogg", SQLITE_PACK_FIND_MODE_GLOB).length() + " sounds with number 1");
	pack.close();
	file_delete("example.pack");
}
```
