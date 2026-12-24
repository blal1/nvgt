# rewind
Move the cursor backward by a number of beats.

`bool tone_synth::rewind(double amount);`

## Arguments:
* double amount: the number of beats to move back by.

## Returns:
bool: true if the cursor was moved, false otherwise.

## Remarks:
Because of a fault in the current version, this almost always fails and returns false, leaving the cursor where it was. Call `seek(0)` and then `rest()` for the distance from the start instead.
