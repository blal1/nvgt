# freq_bend
Generate a frequency with a pitch bend.

`bool freq_bend(double freq, int bend_amount, double length, double bend_start, double bend_length);`

## Arguments:
* double freq: the starting frequency in Hz.
* int bend_amount: the amount to bend the pitch, in semitones.
* double length: the total length of the tone in beats.
* double bend_start: when the bend begins, in beats from the start.
* double bend_length: how long the bend takes to complete, in beats.

## Returns:
bool: true on success, false on failure.

## Remarks:
This method works like `note_bend()` but starts from a specific frequency rather than a musical note.
