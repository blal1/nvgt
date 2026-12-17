# note
Generate a note or chord for a specified number of beats.

`bool note(string note, double length);`

## Arguments:
* string note: a note or comma-separated list of notes to generate.
* double length: the length of the notes in beats.

## Returns:
bool: true on success, false on failure.

## Remarks:
Notes are written as the note letter from A to G (uppercase), followed by the octave number. To sharpen a note, add `#` after the letter. To flatten it, use `b` (lowercase). Middle C is `C4`. Valid notes range from `C0` to `D#8` (or `Eb8`).

Multiple notes can be played together as a chord by separating them with a comma and space, for example `"C4, E4, G4"` for a C major chord. All notes in the list are generated together at the same time.

The length is specified in beats based on the `tempo` property. Use `note_ms()` to specify the length in milliseconds instead.
