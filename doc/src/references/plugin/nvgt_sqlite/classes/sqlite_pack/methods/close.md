# close
Close the pack.

`bool sqlite_pack::close();`

## Returns:
bool: true if the pack was closed, false otherwise.

## Remarks:
This fails while a stream from `get_file()` or a statement from `prepare()` is still in use, so let go of them first.
