# seek_ms
Move the cursor to a position in milliseconds.

`bool tone_synth::seek_ms(int position);`

## Arguments:
* int position: the position to move to, in milliseconds from the start.

## Returns:
bool: true if the cursor was moved, false otherwise.

## Remarks:
This is the same as `seek()`, but takes the position in milliseconds. Because of a fault in the current version, almost every position other than 0 is refused and false is returned, leaving the cursor where it was. To reach any other point, call `seek(0)` and then `rest_ms()` for the distance from the start.
