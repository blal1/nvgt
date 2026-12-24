# raw_seek
Move the file position of the open pack.

`bool pack::raw_seek(int offset);`

## Arguments:
* int offset: the new position in bytes, from the beginning if positive or 0, or from the end if negative.

## Returns:
bool: for a negative offset, true on success. For other offsets the result is currently reversed, so false means success.

## Remarks:
You should not need this. Adding a file to the pack after moving the position damages the pack.
