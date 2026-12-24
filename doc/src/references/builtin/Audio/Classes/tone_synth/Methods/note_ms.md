# note_ms
Write a note with a length in milliseconds.

`bool tone_synth::note_ms(string note, int ms);`

## Arguments:
* string note: the note, such as "C4", "F#3" or "Bb5".
* int ms: the length of the note in milliseconds.

## Returns:
bool: true on success, false if the note is not valid or out of range, or the length is not above 0.

## Remarks:
This is the same as `note()`, but takes its length in milliseconds. The cursor does not move, so call `rest_ms()` with the same length before writing what comes next, or write another one straight away to make a chord.
