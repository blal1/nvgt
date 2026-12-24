# create
Open a pack for reading and writing, and create it if it doesn't exist.

`bool sqlite_pack::create(const string&in filename, const string&in key = "");`

## Arguments:
* const string&in filename: the path to the pack, or ":memory:" for a pack that only exists in memory.
* const string&in key = "": a key to encrypt the pack with, or an empty string for no encryption.

## Returns:
bool: true if the pack was opened, false otherwise.

## Remarks:
If the pack exists already, its files are kept. Call `clear()` if you want to start with an empty one.
