# reset
Remove everything that was written and restore the settings.

`void tone_synth::reset();`

## Remarks:
The cursor goes back to the start and the tempo, volume, pan, transposition and fades return to their defaults. `allow_silent_output` becomes true, as it is in a new object. One setting doesn't end up as it was there: `waveform_type` becomes 1, sawtooth, while a new object uses a sine wave. Set it again after calling this if it matters.
