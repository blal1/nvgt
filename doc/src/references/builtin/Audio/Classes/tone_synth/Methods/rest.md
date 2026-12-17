# rest
Insert a rest or pause into the music for a specified number of beats.

`bool rest(double length);`

## Arguments:
* double length: the number of beats to rest.

## Returns:
bool: true on success, false on failure.

## Remarks:
This method advances the cursor position without generating any sound. It is essential for separating notes and creating rhythmic patterns.

Since the tone_synth supports chords, calling this method before moving on to the next phrase ensures that notes are properly separated in time rather than all playing at once.

This method can also be used as a fast forward option to skip ahead in the composition.
