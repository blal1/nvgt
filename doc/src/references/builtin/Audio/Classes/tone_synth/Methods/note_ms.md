# note_ms
Generate a note or chord for a specified number of milliseconds.

`bool note_ms(string note, int ms);`

## Arguments:
* string note: a note or comma-separated list of notes to generate.
* int ms: the length of the notes in milliseconds.

## Returns:
bool: true on success, false on failure.

## Remarks:
This method works like `note()` but specifies the duration in milliseconds rather than beats. See `note()` for how to format note strings.
