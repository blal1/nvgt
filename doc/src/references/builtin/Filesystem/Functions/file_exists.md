# file_exists
Check for the existence of a particular file.

`bool file_exists(const string&in path);`

## Arguments:
* const string&in path: the path of the file to look for.

## Returns:
bool: true if the file exists, false if it doesn't or if the path is that of a directory.

## Remarks:
This only looks on the disk. To know whether a file is in a pack, use `pack_file::file_exists()`.

Even if the file exists, opening it can fail, so still check whether open worked.

## Example:
```NVGT
void main() {
	if (file_exists("save.dat")) alert("Welcome back", "Your game will be loaded.");
	else alert("Welcome", "This is your first game.");
}
```
