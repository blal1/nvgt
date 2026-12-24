# reset
Remove everything that was written and restore the settings.

`void tone_synth::reset();`

## Remarks:
The cursor goes back to the start and the tempo, volume, pan, transposition and fades return to their defaults. `waveform_type` becomes 1, sawtooth, and `allow_silent_output` becomes true. After this the object is just like a new one.
