# rest_ms
Move the cursor forward by a number of milliseconds.

`bool tone_synth::rest_ms(int ms);`

## Arguments:
* int ms: the number of milliseconds to move by.

## Returns:
bool: true on success, false if the length is not above 0.

## Remarks:
This is the same as `rest()`, but takes its length in milliseconds.
