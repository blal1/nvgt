# seek_ms
Move the cursor to a position in milliseconds.

`bool tone_synth::seek_ms(int position);`

## Arguments:
* int position: the position to move to, in milliseconds from the start.

## Returns:
bool: true if the cursor was moved, false if the position is negative or not before the end of what has been written, in which case the cursor stays where it was.

## Remarks:
This is the same as `seek()`, but takes the position in milliseconds.
