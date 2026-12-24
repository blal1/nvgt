# freq_bend
Write a tone whose frequency slides to another one, with times in beats.

`bool tone_synth::freq_bend(double freq, int bend_amount, double length, double bend_start, double bend_length);`

## Arguments:
* double freq: the frequency in hertz to start from, from 20 to 20000.
* int bend_amount: how far to bend in hertz, up if positive and down if negative.
* double length: the length of the whole tone in beats.
* double bend_start: when the bend begins, in beats from the start of the tone.
* double bend_length: how long the bend takes in beats.

## Returns:
bool: true on success, false if a length is not usable or either frequency is outside 20 to 20000 Hz.

## Remarks:
Note that the amount is in hertz here, while `note_bend()` takes semitones. A tone of 440 Hz with a bend of -200 ends at 240 Hz. With a bend length of 0, the tone jumps to the new frequency at `bend_start`. Like `freq()`, this doesn't move the cursor.
