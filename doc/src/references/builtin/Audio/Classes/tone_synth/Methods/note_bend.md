# note_bend
Generate a note with a pitch bend, sliding the pitch during playback.

`bool note_bend(string note, int bend_amount, double length, double bend_start, double bend_length);`

## Arguments:
* string note: a note or comma-separated list of notes to generate.
* int bend_amount: the amount to bend the pitch, in semitones.
* double length: the total length of the note in beats.
* double bend_start: when the bend begins, in beats from the start of the note.
* double bend_length: how long the bend takes to complete, in beats.

## Returns:
bool: true on success, false on failure.

## Remarks:
A pitch bend smoothly slides the pitch from the original note to the bent pitch. The `bend_amount` is in semitones: positive values bend up, negative values bend down. The bend starts at `bend_start` beats into the note and completes over `bend_length` beats.
