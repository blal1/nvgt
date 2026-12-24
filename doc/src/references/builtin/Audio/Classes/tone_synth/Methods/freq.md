# freq
Write a tone of a given frequency with a length in beats.

`bool tone_synth::freq(double freq, double length);`

## Arguments:
* double freq: the frequency in hertz, from 20 to 20000.
* double length: the length of the tone in beats.

## Returns:
bool: true on success, false if the frequency is out of range or the length is not above 0.

## Remarks:
This is for pitches that aren't musical notes, such as in sound effects. Middle C is about 262 Hz. The cursor does not move, so call `rest()` with the same length before writing what comes next, or write another one straight away to make a chord.

Only one frequency can be given at a time. Use `freq_ms()` to give the length in milliseconds instead.
