# raw_seek
Move the file position of the open pack.

`bool pack::raw_seek(int offset);`

## Arguments:
* int offset: the new position in bytes, from the beginning if positive or 0, or from the end if negative.

## Returns:
bool: true on success, false otherwise.

## Remarks:
You should not need this. Adding a file to the pack after moving the position damages the pack.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
