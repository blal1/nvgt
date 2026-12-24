# tempo
The speed of the song in beats per minute.

`double tone_synth::tempo;`

## Remarks:
This property is used to calculate the duration of notes and rests when specifying lengths in beats. The default value is 120 beats per minute, and values from 1 to 999 are accepted. Others are ignored.

For example, at 120 BPM, one beat lasts 500 milliseconds. At 60 BPM, one beat lasts 1000 milliseconds.
