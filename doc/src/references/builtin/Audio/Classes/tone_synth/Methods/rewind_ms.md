# rewind_ms
Move the cursor backward by a number of milliseconds.

`bool tone_synth::rewind_ms(int amount);`

## Arguments:
* int amount: the number of milliseconds to move back by.

## Returns:
bool: true if the cursor was moved, false otherwise.

## Remarks:
Because of a fault in the current version, this almost always fails and returns false, leaving the cursor where it was. Call `seek(0)` and then `rest_ms()` for the distance from the start instead.
