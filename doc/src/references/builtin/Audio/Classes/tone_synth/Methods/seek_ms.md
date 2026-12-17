# seek_ms
Move the cursor to a specific position in milliseconds.

`bool seek_ms(int position);`

## Arguments:
* int position: the position in milliseconds to seek to.

## Returns:
bool: true on success, false on failure.

## Remarks:
This method works like `seek()` but specifies the position in milliseconds rather than beats.
