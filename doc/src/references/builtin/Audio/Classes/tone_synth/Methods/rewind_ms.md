# rewind_ms
Move the cursor backward by a number of milliseconds.

`bool tone_synth::rewind_ms(int amount);`

## Arguments:
* int amount: the number of milliseconds to move back by.

## Returns:
bool: true if the cursor was moved, false if the amount is negative or goes back further than the start, in which case the cursor stays where it was.

## Remarks:
This is the same as `rewind()`, but takes the amount in milliseconds.
