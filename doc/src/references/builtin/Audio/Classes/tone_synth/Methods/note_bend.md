# note_bend
Write a note whose pitch slides to another one, with times in beats.

`bool tone_synth::note_bend(string note, int bend_amount, double length, double bend_start, double bend_length);`

## Arguments:
* string note: the note to start from, such as "C4".
* int bend_amount: how far to bend in semitones, up if positive and down if negative.
* double length: the length of the whole note in beats.
* double bend_start: when the bend begins, in beats from the start of the note.
* double bend_length: how long the bend takes in beats.

## Returns:
bool: true on success, false if the note is not valid, a length is not usable or the bend would end outside 20 to 20000 Hz.

## Remarks:
The note plays at its own pitch until `bend_start`, slides over `bend_length`, and stays at the new pitch for the rest of its length. Give a bend length above 0, as a bend with no length produces invalid audio. Like `note()`, this doesn't move the cursor.
