# rest
Move the cursor forward by a number of beats.

`bool tone_synth::rest(double length);`

## Arguments:
* double length: the number of beats to move by.

## Returns:
bool: true on success, false if the length is not above 0.

## Remarks:
Notes don't move the cursor, so follow each note or chord with a rest of the same length to put the next one after it, and use a longer one to leave a silence. A rest over something already written leaves it as it is, so this is also the way to move to a later point after `seek(0)`.
