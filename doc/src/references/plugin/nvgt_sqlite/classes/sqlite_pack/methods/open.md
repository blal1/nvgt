# open
Open an existing pack.

1. `bool sqlite_pack::open(const string&in filename, const string&in key = "", const bool rw = false);`
2. `bool sqlite_pack::open(const string&in filename, const int mode, const string&in key = "");`

## Arguments (1):
* const string&in filename: the path to the pack.
* const string&in key = "": the key that the pack is encrypted with, or an empty string if it isn't encrypted.
* const bool rw = false: true if you want to change the pack, false to only read it.

## Arguments (2):
* const string&in filename: the path to the pack.
* const int mode: values of the `pack_open_mode` enum, combined with the `|` operator.
* const string&in key = "": the key that the pack is encrypted with, or an empty string if it isn't encrypted.

## Returns:
bool: true if the pack was opened, false if the file could not be opened.

## Remarks:
If the key is wrong or the file isn't a pack at all, this throws an exception with the text "file is not a database". Use a try block if you want to handle that.

To create a new pack, use the `create()` method.
