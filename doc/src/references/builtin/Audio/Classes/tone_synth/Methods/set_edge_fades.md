# set_edge_fades
Set the fade in and fade out times for subsequently generated notes.

`bool tone_synth::set_edge_fades(int start, int end);`

## Arguments:
* int start: the fade in time in milliseconds.
* int end: the fade out time in milliseconds.

## Returns:
bool: true on success, false if either time is negative.

## Remarks:
There should always be at least a slight fade on all tones to avoid unwanted clicking.

Fades can change the character of a sound. A longer fade in creates a smooth note attack, while a short fade in creates a sharper sound. A longer fade out is useful for simulating instruments like piano or guitar, while a shorter fade out simulates an organ.

If the fade in or fade out exceeds the note's length, they are shortened in proportion to fit.

The default fade in is 8 milliseconds and the default fade out is 12 milliseconds.
