# freq_bend_ms
Generate a frequency with a pitch bend, with all timings in milliseconds.

`bool freq_bend_ms(double freq, int bend_amount, int length, int bend_start, int bend_length);`

## Arguments:
* double freq: the starting frequency in Hz.
* int bend_amount: the amount to bend the pitch, in semitones.
* int length: the total length of the tone in milliseconds.
* int bend_start: when the bend begins, in milliseconds from the start.
* int bend_length: how long the bend takes to complete, in milliseconds.

## Returns:
bool: true on success, false on failure.

## Remarks:
This method works like `freq_bend()` but specifies all durations in milliseconds rather than beats.
