# note_bend_ms
Generate a note with a pitch bend, with all timings in milliseconds.

`bool note_bend_ms(string note, int bend_amount, int length, int bend_start, int bend_length);`

## Arguments:
* string note: a note or comma-separated list of notes to generate.
* int bend_amount: the amount to bend the pitch, in semitones.
* int length: the total length of the note in milliseconds.
* int bend_start: when the bend begins, in milliseconds from the start of the note.
* int bend_length: how long the bend takes to complete, in milliseconds.

## Returns:
bool: true on success, false on failure.

## Remarks:
This method works like `note_bend()` but specifies all durations in milliseconds rather than beats.
