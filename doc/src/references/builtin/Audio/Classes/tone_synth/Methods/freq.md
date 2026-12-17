# freq
Generate a frequency or chord of frequencies for a specified number of beats.

`bool freq(double freq, double length);`

## Arguments:
* double freq: the frequency in Hz to generate (1 to 20000).
* double length: the length of the tone in beats.

## Returns:
bool: true on success, false on failure.

## Remarks:
This method generates a tone at a specific frequency rather than a musical note. Valid frequencies range from 1 to 20000 Hz. For reference, middle C (C4) is approximately 262 Hz.

The length is specified in beats based on the `tempo` property. Use `freq_ms()` to specify the length in milliseconds instead.
