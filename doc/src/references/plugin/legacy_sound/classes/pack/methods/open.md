# open
Open a pack to perform operations on it.

`bool pack::open(const string&in filename, uint mode = PACK_OPEN_MODE_READ, bool memload = false);`

## Arguments:
* const string&in filename: the name of the pack file to open.
* uint mode = PACK_OPEN_MODE_READ: the mode to open the pack in (see `pack_open_modes` for more information).
* bool memload = false: whether the whole pack should be read into memory. This only applies to read mode.

## Returns:
bool: true if the pack was successfully opened with the given mode, false otherwise.

## Remarks:
If another pack is open in this object, it is closed first. Opening fails if the identifier of the file is not that of this object, see `set_pack_identifier()`.

To open a pack that is embedded into the compiled game, begin the filename with `*`, as in `p.open("*embedded.dat");`. Embedded packs can only be opened for reading.

For BGT compatibility, a single `*` as in `p.open("*");` opens the pack that was embedded first.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
