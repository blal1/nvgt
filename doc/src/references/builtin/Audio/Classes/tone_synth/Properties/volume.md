# volume
The volume in decibels for subsequently generated notes.

`double tone_synth::volume;`

## Remarks:
This determines how loudly subsequently generated notes will be played. 0 is the original volume, and -100 is completely silent. The default value is 0. Values outside -100 to 0 are ignored. As with a sound, -6 is half the amplitude, so notes that are to be mixed are usually set between about -20 and 0.
