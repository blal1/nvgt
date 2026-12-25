# pan
The stereo panning for subsequently generated notes.

`double tone_synth::pan;`

## Remarks:
This controls the left-to-right positioning of subsequently generated notes. -100 is far left, 0 is center, and 100 is far right. The default value is 0. Values outside this range are ignored.

The total power stays the same wherever a note is placed. In the center both sides have about 0.71 of the full amplitude, at 50 the left side has about 0.38 and the right side 0.92, and at 100 only the right side is heard. This is much more gradual than the `pan` of a sound, where 50 already leaves almost nothing on the other side.
