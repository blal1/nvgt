# seek
Move the cursor to a specific position in beats.

`bool seek(double position);`

## Arguments:
* double position: the position in beats to seek to.

## Returns:
bool: true on success, false on failure.

## Remarks:
This method sets the cursor position where the next note or rest will be generated. You can use this to go back and add overlapping parts or to skip ahead in your composition.
