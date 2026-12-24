# note_bend_ms
Write a note whose pitch slides to another one, with times in milliseconds.

`bool tone_synth::note_bend_ms(string note, int bend_amount, int length, int bend_start, int bend_length);`

## Arguments:
* string note: the note to start from, such as "C4".
* int bend_amount: how far to bend in semitones, up if positive and down if negative.
* int length: the length of the whole note in milliseconds.
* int bend_start: when the bend begins, in milliseconds from the start of the note.
* int bend_length: how long the bend takes in milliseconds.

## Returns:
bool: true on success, false if the note is not valid, a length is not usable or the bend would end outside 20 to 20000 Hz.

## Remarks:
This is the same as `note_bend()`, but takes its times in milliseconds. Give a bend length above 0, as a bend with no length produces invalid audio.
