# freq_ms
Generate a frequency for a specified number of milliseconds.

`bool freq_ms(double freq, int ms);`

## Arguments:
* double freq: the frequency in Hz to generate (1 to 20000).
* int ms: the length of the tone in milliseconds.

## Returns:
bool: true on success, false on failure.

## Remarks:
This method works like `freq()` but specifies the duration in milliseconds rather than beats.
